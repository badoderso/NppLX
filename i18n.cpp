#include "i18n.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>

#include <algorithm>

namespace {
constexpr qint64 MaxPackBytes = 1024 * 1024;
constexpr int MaxNameBytes = 128;
constexpr int MaxKeyBytes = 512;
constexpr int MaxValueBytes = 16384;
constexpr int MaxStringsPerPack = 4096;
constexpr qint64 MaxTotalPackBytes = 8 * 1024 * 1024;
constexpr int MaxPackFiles = 256;
constexpr int MaxTotalStrings = 16384;

QString cleanExistingDir(const QString &path)
{
    const QFileInfo info(path);
    return info.exists() && info.isDir()
        ? QDir::cleanPath(info.absoluteFilePath()) : QString();
}

QString normalizedLocale(QString locale)
{
    locale = locale.trimmed();
    locale.replace(QLatin1Char('_'), QLatin1Char('-'));
    return locale.toLower();
}

QString baseLocale(const QString &locale)
{
    const int dash = locale.indexOf(QLatin1Char('-'));
    return dash < 0 ? locale : locale.left(dash);
}

bool withinUtf8Limit(const QString &text, int limit)
{
    return text.toUtf8().size() <= limit;
}

int leadingWhitespace(const QString &text)
{
    int count = 0;
    while (count < text.size() && text.at(count).isSpace())
        ++count;
    return count;
}

int trailingWhitespace(const QString &text)
{
    int count = 0;
    while (count < text.size() && text.at(text.size() - count - 1).isSpace())
        ++count;
    return count;
}

QHash<QString, int> placeholderCounts(const QString &text)
{
    static const QRegularExpression expression(QStringLiteral("%[1-4]"));
    QHash<QString, int> counts;
    auto matches = expression.globalMatch(text);
    while (matches.hasNext())
        ++counts[matches.next().captured()];
    return counts;
}
}

I18n &I18n::instance()
{
    static I18n i18n;
    return i18n;
}

QString I18n::t(const char *source)
{
    return t(QString::fromUtf8(source));
}

QString I18n::t(const QString &source)
{
    I18n &self = instance();
    const auto active = self.active_.constFind(source);
    if (active != self.active_.constEnd())
        return active.value();
    const auto english = self.english_.constFind(source);
    if (english != self.english_.constEnd())
        return english.value();
    return source;
}

QStringList I18n::searchPaths()
{
    QStringList candidates;
    const QString overridePaths = qEnvironmentVariable("NPPLX_I18N_PATH");
    if (!overridePaths.isEmpty()) {
        candidates = overridePaths.split(QDir::listSeparator(), Qt::SkipEmptyParts);
    } else {
        candidates.append(QStandardPaths::writableLocation(
            QStandardPaths::AppDataLocation) + QStringLiteral("/i18n"));
        const QString appDir = QCoreApplication::applicationDirPath();
        candidates.append(appDir + QStringLiteral("/i18n"));
        candidates.append(appDir + QStringLiteral("/../share/npplx/i18n"));
        candidates.append(appDir + QStringLiteral("/../i18n"));
        candidates.append(appDir + QStringLiteral("/../../i18n"));
    }

    QStringList result;
    QSet<QString> seen;
    for (const QString &candidate : candidates) {
        const QString path = cleanExistingDir(candidate);
        if (!path.isEmpty() && !seen.contains(path)) {
            seen.insert(path);
            result.append(path);
        }
    }
    return result;
}

void I18n::reload()
{
    packs_.clear();
    active_.clear();
    english_.clear();
    sourceKeys.clear();
    QHash<QString, Pack> byLocale;
    qint64 totalBytes = 0;
    int totalFiles = 0;
    int totalStrings = 0;
    bool limitsReached = false;
    static const QRegularExpression localeRe(
        QStringLiteral("^[a-z]{2,3}(?:-[a-z0-9]{1,8})*$"));

    for (const QString &dirPath : searchPaths()) {
        const QDir dir(dirPath);
        const QStringList files = dir.entryList({QStringLiteral("*.json")},
                                                QDir::Files, QDir::Name);
        for (const QString &fileName : files) {
            if (totalFiles >= MaxPackFiles) {
                limitsReached = true;
                break;
            }
            ++totalFiles;
            const QString path = dir.filePath(fileName);
            QFile file(path);
            const qint64 fileBytes = file.size();
            if (fileBytes > MaxPackBytes)
                continue;
            if (fileBytes > 0)
                totalBytes += fileBytes;
            if (totalBytes > MaxTotalPackBytes) {
                limitsReached = true;
                break;
            }
            if (!file.open(QIODevice::ReadOnly))
                continue;
            const QByteArray data = file.read(MaxPackBytes + 1);
            if (data.size() > MaxPackBytes)
                continue;
            const QJsonDocument document = QJsonDocument::fromJson(data);
            if (!document.isObject())
                continue;
            const QJsonObject root = document.object();
            if (!root.value(QStringLiteral("strings")).isObject())
                continue;
            Pack pack;
            pack.locale = normalizedLocale(
                root.value(QStringLiteral("locale")).toString());
            if (pack.locale.size() > 35 || !localeRe.match(pack.locale).hasMatch()
                || byLocale.contains(pack.locale))
                continue;
            if (normalizedLocale(fileName.left(fileName.size() - 5)) != pack.locale)
                continue;
            pack.nativeName = root.value(QStringLiteral("nativeName")).toString().trimmed();
            pack.englishName = root.value(QStringLiteral("englishName")).toString().trimmed();
            pack.direction = root.value(QStringLiteral("direction")).toString(
                QStringLiteral("ltr")).toLower();
            if (pack.direction != QLatin1String("ltr")
                && pack.direction != QLatin1String("rtl"))
                continue;
            if ((pack.locale == QLatin1String("he")
                 || pack.locale == QLatin1String("yi"))
                && pack.direction != QLatin1String("rtl"))
                continue;
            if (pack.nativeName.isEmpty())
                pack.nativeName = QLocale(pack.locale).nativeLanguageName();
            if (pack.englishName.isEmpty())
                pack.englishName = QLocale(pack.locale).languageToString(
                    QLocale(pack.locale).language());
            if (!withinUtf8Limit(pack.nativeName, MaxNameBytes)
                || !withinUtf8Limit(pack.englishName, MaxNameBytes))
                continue;

            const QJsonObject strings = root.value(QStringLiteral("strings")).toObject();
            if (strings.size() > MaxStringsPerPack)
                continue;
            totalStrings += strings.size();
            if (totalStrings > MaxTotalStrings) {
                limitsReached = true;
                break;
            }
            bool valid = true;
            for (auto it = strings.constBegin(); it != strings.constEnd(); ++it) {
                const QString key = it.key();
                const QString value = it.value().toString();
                if (!it.value().isString() || value.isEmpty()
                    || !withinUtf8Limit(key, MaxKeyBytes)
                    || !withinUtf8Limit(value, MaxValueBytes)
                    || placeholderCounts(key) != placeholderCounts(value)
                    || key.count(QLatin1Char('\n')) != value.count(QLatin1Char('\n'))
                    || leadingWhitespace(key) != leadingWhitespace(value)
                    || trailingWhitespace(key) != trailingWhitespace(value)) {
                    valid = false;
                    break;
                }
                pack.strings.insert(key, value);
            }
            if (valid)
                byLocale.insert(pack.locale, pack);
        }
        if (limitsReached)
            break;
    }
    if (limitsReached) {
        qWarning() << "NppLX i18n: aggregate pack limits reached; remaining packs skipped";
    }

    // German is the canonical source-key registry. English is the fallback
    // registry only when no German master pack is installed.
    auto master = byLocale.constFind(QStringLiteral("de"));
    if (master == byLocale.constEnd())
        master = byLocale.constFind(QStringLiteral("en"));
    if (master != byLocale.constEnd()) {
        for (auto it = master->strings.constBegin(); it != master->strings.constEnd(); ++it)
            sourceKeys.insert(it.key());
    } else {
        for (const Pack &pack : byLocale)
            for (auto it = pack.strings.constBegin(); it != pack.strings.constEnd(); ++it)
                sourceKeys.insert(it.key());
    }

    for (const Pack &pack : byLocale)
        packs_.append(pack);
    for (Pack &pack : packs_) {
        QHash<QString, QString> filtered;
        for (const QString &key : sourceKeys) {
            const auto value = pack.strings.constFind(key);
            if (value != pack.strings.constEnd())
                filtered.insert(key, value.value());
        }
        pack.strings = filtered;
        pack.coverage = sourceKeys.isEmpty() ? 0
            : static_cast<int>((100LL * pack.strings.size()) / sourceKeys.size());
        if (pack.locale == QLatin1String("en"))
            english_ = pack.strings;
    }
    std::sort(packs_.begin(), packs_.end(), [](const Pack &a, const Pack &b) {
        return QString::localeAwareCompare(a.nativeName, b.nativeName) < 0;
    });

    currentLocale = normalizedLocale(currentLocale);
    if (!findPack(currentLocale) && findPack(baseLocale(currentLocale)))
        currentLocale = baseLocale(currentLocale);
    if (!findPack(currentLocale))
        currentLocale = findPack(QStringLiteral("de")) ? QStringLiteral("de")
            : findPack(QStringLiteral("en")) ? QStringLiteral("en")
            : packs_.isEmpty() ? QString() : packs_.first().locale;
    activate();
}

bool I18n::setLocale(const QString &locale)
{
    const QString normalized = normalizedLocale(locale);
    QString resolved = normalized;
    if (!findPack(resolved) && findPack(baseLocale(resolved)))
        resolved = baseLocale(resolved);
    if (!findPack(resolved))
        return false;
    currentLocale = resolved;
    activate();
    return true;
}

void I18n::activate()
{
    active_.clear();
    rtl = false;
    if (const Pack *pack = findPack(currentLocale)) {
        active_ = pack->strings;
        rtl = pack->direction.compare(QLatin1String("rtl"), Qt::CaseInsensitive) == 0;
    }
}

bool I18n::isRtl() const
{
    return rtl;
}

int I18n::coverage(const QString &locale) const
{
    const Pack *pack = findPack(locale);
    return pack ? pack->coverage : 0;
}

const I18n::Pack *I18n::findPack(const QString &locale) const
{
    const QString normalized = normalizedLocale(locale);
    for (const Pack &pack : packs_)
        if (pack.locale == normalized)
            return &pack;
    return nullptr;
}
