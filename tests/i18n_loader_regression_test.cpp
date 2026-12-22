#include "../i18n.h"

#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTextStream>

static int failures = 0;
static int checks = 0;

#define CHECK(cond, msg) do { \
    ++checks; \
    if (!(cond)) { ++failures; \
        printf("FAIL [%s:%d]: %s\n", __FILE__, __LINE__, msg); } \
    else { printf("ok   %s\n", msg); } \
} while (0)

static bool writeBytes(const QString &path, const QByteArray &data)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    return file.write(data) == data.size() && file.flush();
}

static bool writePack(const QString &path, const QString &locale,
                      const QString &direction, const QJsonObject &strings,
                      const QByteArray &padding = QByteArray())
{
    QJsonObject root{
        {QStringLiteral("locale"), locale},
        {QStringLiteral("nativeName"), locale},
        {QStringLiteral("englishName"), locale},
        {QStringLiteral("direction"), direction},
        {QStringLiteral("strings"), strings}
    };
    if (!padding.isEmpty())
        root.insert(QStringLiteral("padding"), QString::fromLatin1(padding));
    return writeBytes(path, QJsonDocument(root).toJson(QJsonDocument::Compact));
}

static QString localeForIndex(int index)
{
    QString locale(3, QLatin1Char('a'));
    for (int position = 2; position >= 0; --position) {
        locale[position] = QLatin1Char('a' + index % 26);
        index /= 26;
    }
    return locale;
}

static qint64 reload(const QStringList &paths)
{
    qputenv("NPPLX_I18N_PATH", paths.join(QDir::listSeparator()).toUtf8());
    QElapsedTimer timer;
    timer.start();
    I18n::instance().reload();
    return timer.elapsed();
}

static void writeMaster(const QString &dir, const QJsonObject &extra = QJsonObject())
{
    QJsonObject german{
        {QStringLiteral("Datei"), QStringLiteral("Datei")},
        {QStringLiteral("%1 Treffer"), QStringLiteral("%1 Treffer")},
        {QStringLiteral("Zeile 1\nZeile 2"), QStringLiteral("Zeile 1\nZeile 2")},
        {QStringLiteral(" Lead"), QStringLiteral(" Lead")},
        {QStringLiteral("Trail "), QStringLiteral("Trail ")}
    };
    QJsonObject english{
        {QStringLiteral("Datei"), QStringLiteral("File")},
        {QStringLiteral("%1 Treffer"), QStringLiteral("%1 matches")},
        {QStringLiteral("Zeile 1\nZeile 2"), QStringLiteral("Line 1\nLine 2")},
        {QStringLiteral(" Lead"), QStringLiteral(" Lead")},
        {QStringLiteral("Trail "), QStringLiteral("Trail ")}
    };
    for (auto it = extra.constBegin(); it != extra.constEnd(); ++it) {
        german.insert(it.key(), it.value());
        english.insert(it.key(), it.value());
    }
    writePack(dir + QStringLiteral("/de.json"), QStringLiteral("de"),
              QStringLiteral("ltr"), german);
    writePack(dir + QStringLiteral("/en.json"), QStringLiteral("en"),
              QStringLiteral("ltr"), english);
}

static void testValidationAndPrecedence()
{
    printf("== I18n: Validierung und First-wins ==\n");
    QTemporaryDir first;
    QTemporaryDir second;
    CHECK(first.isValid() && second.isValid(), "Validierungsverzeichnisse erzeugt");
    writeMaster(first.path());
    writePack(first.path() + QStringLiteral("/fr.json"), QStringLiteral("fr"),
              QStringLiteral("ltr"), QJsonObject{{QStringLiteral("Datei"), QStringLiteral("Fichier")}});
    writePack(second.path() + QStringLiteral("/fr.json"), QStringLiteral("fr"),
              QStringLiteral("ltr"), QJsonObject{{QStringLiteral("Datei"), QStringLiteral("Deux")}});
    writePack(first.path() + QStringLiteral("/es.json"), QStringLiteral("es"),
              QStringLiteral("ltr"), QJsonObject{{QStringLiteral("%1 Treffer"), QStringLiteral("%2 Treffer")}});
    writePack(first.path() + QStringLiteral("/it.json"), QStringLiteral("it"),
              QStringLiteral("ltr"), QJsonObject{{QStringLiteral("Zeile 1\nZeile 2"), QStringLiteral("Zeile 1 Zeile 2")}});
    writePack(first.path() + QStringLiteral("/nl.json"), QStringLiteral("nl"),
              QStringLiteral("ltr"), QJsonObject{{QStringLiteral(" Lead"), QStringLiteral("Lead")}});
    writePack(first.path() + QStringLiteral("/pl.json"), QStringLiteral("pl"),
              QStringLiteral("ltr"), QJsonObject{{QStringLiteral("Trail "), QStringLiteral("Trail")}});
    writePack(first.path() + QStringLiteral("/wrong.json"), QStringLiteral("cs"),
              QStringLiteral("ltr"), QJsonObject{{QStringLiteral("Datei"), QStringLiteral("Soubor")}});
    writePack(first.path() + QStringLiteral("/he.json"), QStringLiteral("he"),
              QStringLiteral("ltr"), QJsonObject{{QStringLiteral("Datei"), QStringLiteral("Kovets")}});
    writePack(first.path() + QStringLiteral("/yi.json"), QStringLiteral("yi"),
              QStringLiteral("rtl"), QJsonObject{{QStringLiteral("Datei"), QStringLiteral("טעקע")}});

    const qint64 elapsed = reload({first.path(), second.path()});
    I18n &i18n = I18n::instance();
    CHECK(elapsed < 2000, "Validierungs-Laden bleibt unter 2s");
    CHECK(i18n.packs().size() == 4, "Nur de/en/fr/yi und erster fr-Pfad bleiben gueltig");
    for (const QString &locale : {QStringLiteral("es"), QStringLiteral("it"),
                                  QStringLiteral("nl"), QStringLiteral("pl"),
                                  QStringLiteral("cs"), QStringLiteral("he")}) {
        CHECK(i18n.findPack(locale) == nullptr, "Ungueltiges Pack wird verworfen");
    }
    const I18n::Pack *yi = i18n.findPack(QStringLiteral("yi"));
    CHECK(yi && yi->direction == QLatin1String("rtl"), "Korrektes RTL-Pack bleibt gueltig");
    CHECK(i18n.setLocale(QStringLiteral("fr"))
              && I18n::t(QStringLiteral("Datei")) == QStringLiteral("Fichier"),
          "Erster Suchpfad hat weiterhin Vorrang");
    CHECK(i18n.sourceKeyCount() == 5, "Coverage-Denominator kommt aus dem deutschen Master");
}

static void testFileLimit()
{
    printf("== I18n: aggregiertes Dateilimit ==\n");
    QTemporaryDir master;
    QTemporaryDir packs;
    writeMaster(master.path());
    for (int index = 0; index < 260; ++index) {
        const QString locale = localeForIndex(index);
        writePack(packs.path() + QStringLiteral("/") + locale + QStringLiteral(".json"),
                  locale, QStringLiteral("ltr"),
                  QJsonObject{{QStringLiteral("Datei"), locale}});
    }
    const qint64 elapsed = reload({master.path(), packs.path()});
    CHECK(elapsed < 2000, "256-Dateien-Limit begrenzt Ladezeit");
    CHECK(I18n::instance().packs().size() == 256,
          "Aggregates Dateilimit stoppt nach 256 Dateien");
    CHECK(I18n::instance().sourceKeyCount() == 5,
          "Zusatzpakete veraendern den Master-Nenner nicht");
}

static void testStringLimit()
{
    printf("== I18n: aggregiertes Stringlimit ==\n");
    QTemporaryDir master;
    QTemporaryDir packs;
    writeMaster(master.path());
    for (int pack = 0; pack < 5; ++pack) {
        QJsonObject strings;
        for (int index = 0; index < 4096; ++index)
            strings.insert(QStringLiteral("k%1").arg(index), QStringLiteral("x"));
        const QString locale = localeForIndex(pack);
        writePack(packs.path() + QStringLiteral("/") + locale + QStringLiteral(".json"),
                  locale, QStringLiteral("ltr"), strings);
    }
    const qint64 elapsed = reload({master.path(), packs.path()});
    CHECK(elapsed < 2000, "Stringlimit begrenzt Ladezeit");
    CHECK(I18n::instance().packs().size() < 7,
          "Aggregates Stringlimit verwirft weitere Pakete");
    CHECK(I18n::instance().sourceKeyCount() == 5,
          "Tausende Fremdschluessel manipulieren die Coverage nicht");
}

static void testByteLimit()
{
    printf("== I18n: aggregiertes Bytelimit ==\n");
    QTemporaryDir master;
    QTemporaryDir packs;
    writeMaster(master.path());
    const QByteArray padding(900 * 1024, 'x');
    for (int pack = 0; pack < 10; ++pack) {
        const QString locale = localeForIndex(pack);
        writePack(packs.path() + QStringLiteral("/") + locale + QStringLiteral(".json"),
                  locale, QStringLiteral("ltr"),
                  QJsonObject{{QStringLiteral("Datei"), locale}}, padding);
    }
    const qint64 elapsed = reload({master.path(), packs.path()});
    CHECK(elapsed < 3000, "Bytelimit begrenzt Ladezeit");
    CHECK(I18n::instance().packs().size() < 12,
          "Aggregates Bytelimit stoppt weitere Pakete");
    CHECK(I18n::instance().sourceKeyCount() == 5,
          "Bytelimit laesst den deutschen Master intakt");
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("NppLX-i18n-loader-test"));
    QCoreApplication::setOrganizationName(QStringLiteral("NppLX-i18n-loader-test"));
    testValidationAndPrecedence();
    testFileLimit();
    testStringLimit();
    testByteLimit();
    printf("\n==== I18N-LOADER: %d Checks, %d Fehler ====\n", checks, failures);
    return failures ? 1 : 0;
}
