#pragma once

#include <QHash>
#include <QList>
#include <QSet>
#include <QString>
#include <QStringList>

// Drop-in JSON translations with English fallback. Packs are data, not code.
class I18n
{
public:
    struct Pack {
        QString locale;
        QString nativeName;
        QString englishName;
        QString direction = QStringLiteral("ltr");
        QHash<QString, QString> strings;
        int coverage = 0;
    };

    static I18n &instance();
    static QString t(const char *source);
    static QString t(const QString &source);

    void reload();
    bool setLocale(const QString &locale);
    QString locale() const { return currentLocale; }
    bool isRtl() const;
    int coverage(const QString &locale) const;
    int sourceKeyCount() const { return sourceKeys.size(); }
    const Pack *findPack(const QString &locale) const;
    QList<Pack> packs() const { return packs_; }
    static QStringList searchPaths();

private:
    I18n() = default;
    void activate();

    QList<Pack> packs_;
    QHash<QString, QString> active_;
    QHash<QString, QString> english_;
    QSet<QString> sourceKeys;
    QString currentLocale = QStringLiteral("de");
    bool rtl = false;
};
