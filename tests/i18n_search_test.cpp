// Focused I18n, search, keyboard and security regression tests (offscreen).
#define main npplx_app_main
#define protected public
#include "../main.cpp"
#undef main
#undef protected

#include <QElapsedTimer>
#include <QEventLoop>
#include <QJsonDocument>
#include <QJsonObject>
#include <QThread>
#include <QTimer>

static int failures = 0;
static int checks = 0;

#define CHECK(cond, msg) do { \
    ++checks; \
    if (!(cond)) { ++failures; \
        printf("FAIL [%s:%d]: %s\n", __FILE__, __LINE__, msg); } \
    else { printf("ok   %s\n", msg); } \
} while (0)

static bool waitFor(const std::function<bool()> &condition, int timeoutMs = 8000)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < timeoutMs) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 30);
        if (condition())
            return true;
        QThread::msleep(10);
    }
    return condition();
}

static bool writeBytes(const QString &path, const QByteArray &data)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    return file.write(data) == data.size() && file.flush();
}

static QByteArray readBytes(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return QByteArray();
    return file.readAll();
}

static Editor *newDoc(MainWindow &window, const QString &text)
{
    window.newDocument();
    Editor *editor = window.currentEditor();
    editor->setText(text);
    editor->setModified(false);
    editor->setSelection(0, 0, 0, 0);
    return editor;
}

static QJsonObject packObject(const QString &locale, const QString &direction,
                              const QJsonObject &strings)
{
    return QJsonObject{
        {QStringLiteral("locale"), locale},
        {QStringLiteral("nativeName"), locale},
        {QStringLiteral("englishName"), locale},
        {QStringLiteral("direction"), direction},
        {QStringLiteral("strings"), strings},
    };
}

static void writePack(const QString &path, const QJsonObject &object)
{
    writeBytes(path, QJsonDocument(object).toJson(QJsonDocument::Compact));
}

static void testRealPacks(const QString &root)
{
    printf("== Focused: installierte Sprachpakete ==\n");
    qputenv("NPPLX_I18N_PATH", QFileInfo(root + QStringLiteral("/i18n")).absoluteFilePath().toUtf8());
    I18n &i18n = I18n::instance();
    QElapsedTimer timer;
    timer.start();
    i18n.reload();
    const qint64 reloadMs = timer.elapsed();
    printf("info: 82 Packs in %lld ms geladen\n", static_cast<long long>(reloadMs));
    CHECK(reloadMs < 2000, "Sprachpakete laden unter 2 s");
    CHECK(i18n.packs().size() == 82, "82 Sprachpakete sind auffindbar");
    CHECK(i18n.sourceKeyCount() == 301, "301 kanonische UI-Quelltexte");
    const QStringList euOfficial = {
        QStringLiteral("bg"), QStringLiteral("hr"), QStringLiteral("cs"),
        QStringLiteral("da"), QStringLiteral("nl"), QStringLiteral("en"),
        QStringLiteral("et"), QStringLiteral("fi"), QStringLiteral("fr"),
        QStringLiteral("de"), QStringLiteral("el"), QStringLiteral("hu"),
        QStringLiteral("ga"), QStringLiteral("it"), QStringLiteral("lv"),
        QStringLiteral("lt"), QStringLiteral("mt"), QStringLiteral("pl"),
        QStringLiteral("pt"), QStringLiteral("ro"), QStringLiteral("sk"),
        QStringLiteral("sl"), QStringLiteral("es"), QStringLiteral("sv")
    };
    bool allEuOfficialPresent = true;
    for (const QString &locale : euOfficial)
        allEuOfficialPresent = allEuOfficialPresent && i18n.findPack(locale);
    CHECK(allEuOfficialPresent, "Alle 24 EU-Amtssprachen besitzen ein Pack");
    bool allPacksActivate = true;
    bool allDirectionsMatch = true;
    const QList<I18n::Pack> packs = i18n.packs();
    for (const I18n::Pack &pack : packs) {
        allPacksActivate = allPacksActivate && i18n.setLocale(pack.locale);
        allDirectionsMatch = allDirectionsMatch
            && i18n.isRtl() == (pack.direction == QLatin1String("rtl"));
    }
    CHECK(allPacksActivate && packs.size() == 82, "Alle 82 Sprachpakete lassen sich aktivieren");
    CHECK(allDirectionsMatch, "LTR/RTL Richtung stimmt bei allen 82 Sprachpaketen");
    (void)i18n.setLocale(QStringLiteral("de"));
    CHECK(i18n.coverage(QStringLiteral("de")) == 100, "Deutsch ist vollstaendig");
    CHECK(i18n.coverage(QStringLiteral("en")) == 100, "Englisch ist vollstaendig");
    CHECK(i18n.setLocale(QStringLiteral("en")), "Englisch aktivieren");
    CHECK(I18n::t("Datei") == QStringLiteral("File"), "englische Menueuebersetzung");
    const QString englishFallback = I18n::t("Blockkommentar umschalten");
    CHECK(i18n.setLocale(QStringLiteral("fr")), "Franzoesisch aktivieren");
    CHECK(I18n::t("Datei") == QStringLiteral("Fichier"), "franzoesische Kernuebersetzung");
    CHECK(I18n::t("Blockkommentar umschalten") == englishFallback,
          "fehlender Teilpack-Text faellt auf Englisch zurueck");
    const I18n::Pack *french = i18n.findPack(QStringLiteral("fr"));
    CHECK(french != nullptr, "franzoesisches Pack vorhanden");
    if (french) {
        const int expected = 100 * french->strings.size() / i18n.sourceKeyCount();
        CHECK(i18n.coverage(QStringLiteral("fr")) == expected && expected < 100,
              "Teilpack-Coverage ist ehrlich und exakt");
    }
    CHECK(i18n.setLocale(QStringLiteral("he")) && i18n.isRtl(), "Hebraeisch aktiviert RTL");
    CHECK(i18n.setLocale(QStringLiteral("de-AT")), "regionale Variante wird akzeptiert");
    CHECK(i18n.locale() == QStringLiteral("de") && !i18n.isRtl(),
          "de-AT faellt auf deutsches Basis-Pack und LTR zurueck");
    CHECK(!i18n.setLocale(QStringLiteral("zz")), "unbekannte Locale wird abgelehnt");
    CHECK(i18n.setLocale(QStringLiteral("de")), "Deutsch fuer UI-Tests wiederherstellen");
}

static void testInvalidPacks(const QString &root)
{
    printf("== Focused: Sprachpaket-Grenzfaelle ==\n");
    QTemporaryDir temporary;
    CHECK(temporary.isValid(), "isoliertes Pack-Verzeichnis erzeugt");
    if (!temporary.isValid())
        return;
    const QString first = temporary.path() + QStringLiteral("/first");
    const QString second = temporary.path() + QStringLiteral("/second");
    CHECK(QDir().mkpath(first) && QDir().mkpath(second), "zwei Pack-Suchpfade erzeugt");
    writePack(first + QStringLiteral("/de.json"), packObject(
        QStringLiteral("de"), QStringLiteral("ltr"),
        QJsonObject{{QStringLiteral("Datei"), QStringLiteral("Datei")},
                    {QStringLiteral("Speichern"), QStringLiteral("Speichern")}}));
    writePack(first + QStringLiteral("/en.json"), packObject(
        QStringLiteral("en"), QStringLiteral("ltr"),
        QJsonObject{{QStringLiteral("Datei"), QStringLiteral("File")},
                    {QStringLiteral("Speichern"), QStringLiteral("Save")}}));
    writePack(first + QStringLiteral("/fr.json"), packObject(
        QStringLiteral("fr"), QStringLiteral("ltr"),
        QJsonObject{{QStringLiteral("Datei"), QStringLiteral("Fichier")},
                    {QStringLiteral("view/fontsize"), QStringLiteral("hacked")}}));
    writePack(second + QStringLiteral("/fr.json"), packObject(
        QStringLiteral("fr"), QStringLiteral("ltr"),
        QJsonObject{{QStringLiteral("Datei"), QStringLiteral("Deux")}}));
    writePack(first + QStringLiteral("/bad.json"), packObject(
        QStringLiteral("bad locale"), QStringLiteral("ltr"),
        QJsonObject{{QStringLiteral("Datei"), QStringLiteral("Bad")}}));
    writePack(first + QStringLiteral("/es.json"), packObject(
        QStringLiteral("es"), QStringLiteral("sideways"),
        QJsonObject{{QStringLiteral("Datei"), QStringLiteral("Archivo")}}));
    writePack(first + QStringLiteral("/it.json"), packObject(
        QStringLiteral("it"), QStringLiteral("ltr"),
        QJsonObject{{QStringLiteral("Datei"), 42}}));
    QJsonObject hugeStrings;
    for (int i = 0; i <= 4096; ++i)
        hugeStrings.insert(QStringLiteral("k%1").arg(i), QStringLiteral("x"));
    writePack(first + QStringLiteral("/nl.json"), packObject(
        QStringLiteral("nl"), QStringLiteral("ltr"), hugeStrings));
    QJsonObject hugeName = packObject(
        QStringLiteral("sv"), QStringLiteral("ltr"),
        QJsonObject{{QStringLiteral("Datei"), QStringLiteral("Fil")}});
    hugeName[QStringLiteral("nativeName")] = QString(129, QLatin1Char('x'));
    writePack(first + QStringLiteral("/sv.json"), hugeName);
    QJsonObject huge = packObject(
        QStringLiteral("pt"), QStringLiteral("ltr"),
        QJsonObject{{QStringLiteral("Datei"), QStringLiteral("Ficheiro")}});
    huge[QStringLiteral("padding")] = QString(1024 * 1024, QLatin1Char('x'));
    writePack(first + QStringLiteral("/pt.json"), huge);

    const QByteArray paths = first.toUtf8() + QDir::listSeparator().toLatin1() + second.toUtf8();
    qputenv("NPPLX_I18N_PATH", paths);
    I18n &i18n = I18n::instance();
    i18n.reload();
    CHECK(i18n.packs().size() == 3, "nur de, en und erstes fr-Pack bleiben gueltig");
    CHECK(i18n.findPack(QStringLiteral("bad locale")) == nullptr, "ungueltige Locale ignoriert");
    CHECK(i18n.findPack(QStringLiteral("es")) == nullptr, "ungueltige Schreibrichtung ignoriert");
    CHECK(i18n.findPack(QStringLiteral("it")) == nullptr, "nicht-string Wert ignoriert");
    CHECK(i18n.findPack(QStringLiteral("nl")) == nullptr, "zu viele Strings ignoriert");
    CHECK(i18n.findPack(QStringLiteral("sv")) == nullptr, "zu langer Paketname ignoriert");
    CHECK(i18n.findPack(QStringLiteral("pt")) == nullptr, "uebergrosses Pack ignoriert");
    CHECK(i18n.setLocale(QStringLiteral("fr")), "erstes fr-Pack aktiviert");
    CHECK(I18n::t("Datei") == QStringLiteral("Fichier"), "erster Suchpfad hat Vorrang");
    CHECK(I18n::t("Speichern") == QStringLiteral("Save"), "isolierter Fallback funktioniert");
    CHECK(I18n::t("view/fontsize") == QStringLiteral("view/fontsize"),
          "fremde Technik-Schluessel werden herausgefiltert");
    CHECK(i18n.coverage(QStringLiteral("fr")) == 50, "Coverage nutzt deutschen Master");

    qputenv("NPPLX_I18N_PATH", QFileInfo(root + QStringLiteral("/i18n")).absoluteFilePath().toUtf8());
    i18n.reload();
    CHECK(i18n.packs().size() == 82 && i18n.setLocale(QStringLiteral("de")),
          "echte Packs nach Isolation wiederhergestellt");
}

static void testRegexAndUnicode(MainWindow &window)
{
    printf("== Focused: Regex-Limits und Unicode ==\n");
    Editor *editor = newDoc(window, QString(28, QLatin1Char('a')) + QLatin1Char('b'));
    QElapsedTimer timer;
    timer.start();
    const int attackCount = window.countMatches(
        editor, QStringLiteral("^(a+)+$"), true, false, false);
    const qint64 attackMs = timer.elapsed();
    printf("info: katastrophaler Regex in %lld ms gestoppt\n", static_cast<long long>(attackMs));
    CHECK(attackMs < 1000, "katastrophaler Regex blockiert nicht");
    CHECK(attackCount == 0 && window.lastSearchResult == RegexRunResult::LimitReached,
          "PCRE2-Matchlimit wird als Limit und nicht als Nicht-Treffer gemeldet");

    editor = newDoc(window, QStringLiteral("ab"));
    CHECK(window.countMatches(editor, QStringLiteral("(?<=a)b"), true, false, false) == 1,
          "Lookbehind funktioniert in der gemeinsamen Engine");
    window.showFindDialog();
    FindReplaceDialog *dialog = window.findDialog;
    dialog->editFind->setText(QStringLiteral("(?<=a)b"));
    dialog->editReplace->clear();
    dialog->checkRegex->setChecked(true);
    dialog->checkCase->setChecked(false);
    dialog->checkWord->setChecked(false);
    dialog->checkSelection->setChecked(false);
    dialog->resetSearchRange();
    editor->setCursorPosition(0, 0);
    CHECK(dialog->findFrom(false) && editor->selectedText() == QStringLiteral("b"),
          "Einzelsuche und Zaehlung verwenden dasselbe Lookbehind");
    window.findAllInDocument();
    QTreeWidgetItem *root = window.resultsTree->topLevelItem(0);
    CHECK(root && root->childCount() == 1, "Find All nutzt ebenfalls Lookbehind");
    dialog->hide();

    editor = newDoc(window, QString::fromUtf8("a\xF0\x9F\x98\x80" "b"));
    dialog->editFind->setText(QStringLiteral("b"));
    dialog->checkRegex->setChecked(false);
    window.findAllInDocument();
    root = window.resultsTree->topLevelItem(0);
    QTreeWidgetItem *hit = root && root->childCount() == 1 ? root->child(0) : nullptr;
    CHECK(hit != nullptr, "Nicht-BMP-Treffer vorhanden");
    if (hit) {
        CHECK(hit->data(0, Qt::UserRole + 2).toInt() == 2,
              "Emoji zaehlt als ein Codepoint in der Spalte");
        emit window.resultsTree->itemActivated(hit, 0);
        CHECK(editor->selectedText() == QStringLiteral("b"),
              "Find All springt hinter Emoji zur exakten Position");
    }
    CHECK(window.countMatches(editor, QStringLiteral("x*"), true, false, false) == 4,
          "leere Treffer zaehlen Codepoints plus Dateiende");

    dialog->editFind->setText(QStringLiteral("x*"));
    dialog->editReplace->setText(QStringLiteral("-"));
    dialog->checkRegex->setChecked(true);
    dialog->checkSelection->setChecked(false);
    dialog->resetSearchRange();
    dialog->replaceAll();
    CHECK(editor->text() == QString::fromUtf8("-a-\xF0\x9F\x98\x80-b-"),
          "leere Ersetzungen erhalten Nicht-BMP-Byteoffsets");

    editor = newDoc(window, QString::fromUtf8("a\xF0\x9F\x98\x80" "foo123"));
    dialog->editFind->setText(QStringLiteral("([a-z]+)([0-9]+)"));
    dialog->editReplace->setText(QStringLiteral("\\2-\\1"));
    dialog->resetSearchRange();
    dialog->replaceAll();
    CHECK(editor->text() == QString::fromUtf8("a\xF0\x9F\x98\x80" "123-foo"),
          "Capture-Ersetzung bleibt hinter Emoji korrekt");

    editor = newDoc(window, QStringLiteral("ab"));
    dialog->editFind->setText(QStringLiteral("x*"));
    dialog->editReplace->clear();
    dialog->resetSearchRange();
    editor->setCursorPosition(0, 0);
    dialog->replaceOne();
    long position = editor->SendScintilla(QsciScintillaBase::SCI_GETCURRENTPOS);
    CHECK(position == 0, "leere Ersetzung startet am Dateianfang");
    dialog->replaceOne();
    position = editor->SendScintilla(QsciScintillaBase::SCI_GETCURRENTPOS);
    CHECK(position == 1, "zweite leere Ersetzung schreitet ein Zeichen fort");
    dialog->replaceOne();
    position = editor->SendScintilla(QsciScintillaBase::SCI_GETCURRENTPOS);
    CHECK(position == 2, "dritte leere Ersetzung erreicht Dateiende");
    printf("info: Scintilla Ende=%ld, relative+1=%ld, Selection=%ld..%ld\n",
           editor->SendScintilla(QsciScintillaBase::SCI_GETLENGTH),
           editor->SendScintilla(QsciScintillaBase::SCI_POSITIONRELATIVE, position, 1L),
           editor->SendScintilla(QsciScintillaBase::SCI_GETSELECTIONSTART),
           editor->SendScintilla(QsciScintillaBase::SCI_GETSELECTIONEND));
    dialog->replaceOne();
    position = editor->SendScintilla(QsciScintillaBase::SCI_GETCURRENTPOS);
    printf("info: Position nach vierter leerer Ersetzung: %ld\n", position);
    dialog->replaceOne();
    position = editor->SendScintilla(QsciScintillaBase::SCI_GETCURRENTPOS);
    printf("info: Position nach fuenfter leerer Ersetzung: %ld, Text: %s\n",
           position, editor->text().toUtf8().constData());
    CHECK(editor->text() == QStringLiteral("ab") && position == 2,
          "leere Ersetzung haengt nicht am Dateiende");

    timer.start();
    window.countMatches(editor, QStringLiteral("["), true, false, false);
    CHECK(timer.elapsed() < 1000 && window.lastSearchResult == RegexRunResult::InvalidPattern,
          "ungueltiger Regex wird schnell als solcher erkannt");
    dialog->hide();
}

static QAction *findAction(QMenu *menu, const QString &text)
{
    for (QAction *action : menu->actions()) {
        if (action->text() == text)
            return action;
        if (action->menu())
            if (QAction *nested = findAction(action->menu(), text))
                return nested;
    }
    return nullptr;
}

static QAction *findAction(MainWindow &window, const QString &text)
{
    for (QAction *action : window.menuBar()->actions())
        if (action->menu())
            if (QAction *nested = findAction(action->menu(), text))
                return nested;
    return nullptr;
}

static void testCommentsAndShortcuts(MainWindow &window)
{
    printf("== Focused: Kommentare und Shortcuts ==\n");
    Editor *editor = newDoc(window, QStringLiteral("int x;"));
    editor->lang = QStringLiteral("C++");
    editor->setCursorPosition(0, 0);
    window.toggleBlockComment();
    CHECK(editor->text() == QStringLiteral("/* int x; */"), "C-Blockkommentar setzen");
    window.toggleBlockComment();
    CHECK(editor->text() == QStringLiteral("int x;"), "C-Blockkommentar entfernen");

    editor->setText(QStringLiteral("one\ntwo"));
    editor->selectAll(true);
    window.toggleBlockComment();
    CHECK(editor->text() == QStringLiteral("/* one\ntwo */"), "Blockkommentar umschliesst Auswahl");
    window.toggleBlockComment();
    CHECK(editor->text() == QStringLiteral("one\ntwo"), "Blockkommentar-Auswahl roundtrip");

    editor->lang = QStringLiteral("HTML");
    editor->setText(QStringLiteral("one"));
    editor->selectAll(true);
    window.toggleBlockComment();
    CHECK(editor->text() == QStringLiteral("<!-- one -->"), "HTML-Blockpaar");
    editor->lang = QStringLiteral("Python");
    editor->setText(QStringLiteral("one"));
    editor->selectAll(true);
    window.toggleBlockComment();
    CHECK(editor->text() == QStringLiteral("\"\"\" one \"\"\""), "Python-Docstring-Block");
    editor->lang = QStringLiteral("Bash");
    editor->setText(QStringLiteral("one"));
    editor->selectAll(true);
    window.toggleBlockComment();
    CHECK(editor->text() == QStringLiteral("one"), "Sprache ohne Blockpaar bleibt unveraendert");

    QAction *line = findAction(window, I18n::t("Zeilenkommentar umschalten"));
    QAction *block = findAction(window, I18n::t("Blockkommentar umschalten"));
    CHECK(line && line->shortcuts().contains(QKeySequence(QStringLiteral("Ctrl+/"))),
          "Ctrl+/ als Linienkommentar-Alternative");
    CHECK(block && block->shortcuts().contains(QKeySequence(QStringLiteral("Ctrl+Shift+/"))),
          "Ctrl+Shift+/ als Blockkommentar-Alternative");
    QAction *saveAs = findAction(window, I18n::t("Speichern unter ..."));
    QAction *saveAll = findAction(window, I18n::t("Alle speichern"));
    CHECK(saveAs && saveAs->shortcut() == QKeySequence(QStringLiteral("Ctrl+Alt+S")),
          "Save As entspricht Notepad++");
    CHECK(saveAll && saveAll->shortcut() == QKeySequence(QStringLiteral("Ctrl+Shift+S")),
          "Save All entspricht Notepad++");

    QHash<QString, QAction *> seen;
    bool duplicate = false;
    std::function<void(QMenu *)> collect = [&](QMenu *menu) {
        for (QAction *action : menu->actions()) {
            if (action->menu()) {
                collect(action->menu());
                continue;
            }
            for (const QKeySequence &shortcut : action->shortcuts()) {
                const QString key = shortcut.toString(QKeySequence::PortableText);
                if (key.isEmpty())
                    continue;
                if (seen.contains(key) && seen.value(key) != action) {
                    duplicate = true;
                    printf("info: Shortcut-Konflikt %s\n", key.toUtf8().constData());
                }
                seen.insert(key, action);
            }
        }
    };
    for (QAction *action : window.menuBar()->actions())
        if (action->menu())
            collect(action->menu());
    CHECK(!duplicate, "keine Kollision zwischen verschiedenen Menueaktionen");
}

static void testModalKeyboard(MainWindow &window)
{
    printf("== Focused: Paletten- und Handbuch-Tastatur ==\n");
    bool paletteRan = false;
    QTimer::singleShot(0, &window, [&] {
        paletteRan = true;
        auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        CHECK(dialog != nullptr, "Befehlspalette ist modal erreichbar");
        if (!dialog)
            return;
        auto *filter = dialog->findChild<QLineEdit *>();
        auto *list = dialog->findChild<QListWidget *>();
        CHECK(filter && list && list->count() > 10, "Palette enthaelt Filter und Befehle");
        if (!filter || !list)
            return;
        list->setCurrentRow(0);
        QKeyEvent down(QEvent::KeyPress, Qt::Key_Down, Qt::NoModifier);
        QCoreApplication::sendEvent(filter, &down);
        CHECK(list->currentRow() == 1, "Pfeil unten aus Filter bewegt Befehlsliste");
        const int total = list->count();
        filter->setText(I18n::t("Beenden"));
        QCoreApplication::processEvents();
        int visible = 0;
        for (int i = 0; i < list->count(); ++i)
            if (!list->item(i)->isHidden())
                ++visible;
        CHECK(visible > 0 && visible < total, "Palettenfilter reduziert sichtbare Befehle");
        dialog->reject();
    });
    QTimer::singleShot(8000, &window, [] {
        if (QWidget *dialog = QApplication::activeModalWidget())
            dialog->close();
    });
    window.showCommandPalette();
    CHECK(paletteRan, "Paletten-Testcallback ausgefuehrt");

    bool manualRan = false;
    QElapsedTimer timer;
    timer.start();
    QTimer::singleShot(0, &window, [&] {
        manualRan = true;
        auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        CHECK(dialog != nullptr, "F1-Handbuch ist modal erreichbar");
        if (!dialog)
            return;
        auto *filter = dialog->findChild<QLineEdit *>();
        auto *tree = dialog->findChild<QTreeWidget *>();
        CHECK(filter && tree, "Handbuch enthaelt Filter und Baum");
        if (!filter || !tree)
            return;
        int entries = 0;
        for (int i = 0; i < tree->topLevelItemCount(); ++i)
            entries += tree->topLevelItem(i)->childCount();
        CHECK(tree->topLevelItemCount() >= 5 && entries > 50,
              "Handbuch enthaelt kuratierte und menueabgeleitete Eintraege");
        QTreeWidgetItem *before = tree->currentItem();
        QKeyEvent down(QEvent::KeyPress, Qt::Key_Down, Qt::NoModifier);
        QCoreApplication::sendEvent(filter, &down);
        CHECK(tree->currentItem() != before, "Pfeil unten aus Handbuchfilter bewegt Baum");
        filter->setText(I18n::t("Blockkommentar umschalten"));
        QCoreApplication::processEvents();
        int visible = 0;
        for (int i = 0; i < tree->topLevelItemCount(); ++i) {
            QTreeWidgetItem *category = tree->topLevelItem(i);
            for (int j = 0; j < category->childCount(); ++j)
                if (!category->child(j)->isHidden())
                    ++visible;
        }
        CHECK(visible > 0 && visible < entries, "Handbuchfilter findet Blockkommentar gezielt");
        QKeyEvent escape(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
        QCoreApplication::sendEvent(dialog, &escape);
        QCoreApplication::processEvents();
        CHECK(!dialog->isVisible(), "Esc schliesst das Handbuch");
        if (dialog->isVisible())
            dialog->reject();
    });
    QTimer::singleShot(10000, &window, [] {
        if (QWidget *dialog = QApplication::activeModalWidget())
            dialog->close();
    });
    window.showManual();
    const qint64 elapsed = timer.elapsed();
    printf("info: Handbuch inkl. Test in %lld ms\n", static_cast<long long>(elapsed));
    CHECK(manualRan && elapsed < 5000, "Handbuch oeffnet und filtert ohne Lagg");
}

static void testEolAndBom(MainWindow &window)
{
    printf("== Focused: EOL-Modified und BOM-Fallback ==\n");
    Editor *editor = newDoc(window, QStringLiteral("a\nb\n"));
    editor->setModified(false);
    const int current = editor->eolMode();
    for (QAction *action : window.eolActions) {
        if (action->property("eol").toInt() == current)
            action->trigger();
    }
    CHECK(!editor->isModified(), "aktiven EOL-Modus erneut waehlen markiert nicht");
    const int other = current == QsciScintilla::EolUnix
        ? QsciScintilla::EolWindows : QsciScintilla::EolUnix;
    for (QAction *action : window.eolActions) {
        if (action->property("eol").toInt() == other)
            action->trigger();
    }
    CHECK(editor->isModified() && editor->eolMode() == other,
          "echter EOL-Wechsel markiert und konvertiert");

    const QByteArray invalidLe = QByteArray("\xFF\xFE\x00\xD8", 4);
    QString encoding;
    const QString decodedLe = decodeTextBytes(invalidLe, &encoding);
    CHECK(encoding == QStringLiteral("ansi") && decodedLe.toLatin1() == invalidLe,
          "ungueltiges UTF-16LE mit BOM bleibt byte-erhaltend");
    const QByteArray invalidBe = QByteArray("\xFE\xFF\xD8\x00", 4);
    const QString decodedBe = decodeTextBytes(invalidBe, &encoding);
    CHECK(encoding == QStringLiteral("ansi") && decodedBe.toLatin1() == invalidBe,
          "ungueltiges UTF-16BE mit BOM bleibt byte-erhaltend");
    const QByteArray invalidUtf8 = QByteArray("\xEF\xBB\xBF\xC3\x28", 5);
    const QString decodedUtf8 = decodeTextBytes(invalidUtf8, &encoding);
    CHECK(encoding == QStringLiteral("ansi") && decodedUtf8.toLatin1() == invalidUtf8,
          "ungueltiges UTF-8 mit BOM bleibt byte-erhaltend");
    const QByteArray validEmoji = QByteArray("\xFF\xFE\x3D\xD8\x00\xDE\x62\x00", 8);
    CHECK(decodeTextBytes(validEmoji, &encoding) == QString::fromUtf8("\xF0\x9F\x98\x80" "b")
              && encoding == QStringLiteral("utf-16-le"),
          "gueltiges Nicht-BMP-UTF-16LE wird korrekt dekodiert");
    const QByteArray invalidUtf32("\xFF\xFE\x00\x00\x00\xD8\x00\x00", 8);
    bool encodingWarning = false;
    const QString decodedUtf32 = decodeTextBytes(invalidUtf32, &encoding, &encodingWarning);
    CHECK(encoding == QStringLiteral("ansi") && decodedUtf32.toLatin1() == invalidUtf32
              && encodingWarning,
          "ungueltiges UTF-32 mit BOM bleibt byte-erhaltend und warnt");
    const QByteArray nulUtf8("A\0B", 3);
    const QString decodedNul = decodeTextBytes(nulUtf8, &encoding, &encodingWarning);
    CHECK(encoding == QStringLiteral("utf-8") && decodedNul.size() == 3
              && decodedNul.at(1) == QLatin1Char('\0') && encodingWarning,
          "NUL in UTF-8 bleibt erhalten und loest eine Warnung aus");
}

static void testPdfSymlink()
{
    printf("== Focused: PDF-Symlink-Schutz ==\n");
    QTemporaryDir temporary;
    CHECK(temporary.isValid(), "PDF-Symlink-Testverzeichnis");
    if (!temporary.isValid())
        return;
    const QString target = temporary.path() + QStringLiteral("/target.txt");
    const QString link = temporary.path() + QStringLiteral("/out.pdf");
    CHECK(writeBytes(target, QByteArray("ORIGINAL")), "PDF-Angriffsziel angelegt");
    CHECK(QFile::link(target, link), "PDF-Symlink angelegt");
    QString error;
    CHECK(!writePdfFromHtml(QStringLiteral("<p>x</p>"), QString(), link, &error),
          "zentraler PDF-Export lehnt Symlink ab");
    CHECK(readBytes(target) == QByteArray("ORIGINAL") && QFileInfo(link).isSymLink(),
          "Symlink-Ziel und Link bleiben unveraendert");
    CHECK(pathsReferToSameFile(target, temporary.path() + QStringLiteral("/./target.txt")),
          "kanonische Pfadidentitaet wird erkannt");
}

static bool processGoneOrZombie(qint64 pid)
{
    if (pid <= 0)
        return true;
    if (::kill(static_cast<pid_t>(pid), 0) != 0)
        return errno == ESRCH;
    const QByteArray stat = readBytes(QStringLiteral("/proc/%1/stat").arg(pid));
    const int end = stat.lastIndexOf(')');
    return end >= 0 && end + 2 < stat.size() && stat.at(end + 2) == 'Z';
}

static bool processIgnoresSignal(qint64 pid, int signalNumber)
{
    const QByteArray status = readBytes(QStringLiteral("/proc/%1/status").arg(pid));
    const int position = status.indexOf("SigIgn:");
    if (position < 0)
        return false;
    const QByteArray value = status.mid(position + 7).trimmed().split('\n').first();
    bool ok = false;
    const qulonglong mask = value.toULongLong(&ok, 16);
    return ok && signalNumber > 0 && signalNumber < 64
           && (mask & (1ULL << (signalNumber - 1))) != 0;
}

static void testProcessTree(MainWindow &window)
{
    printf("== Focused: Prozessgruppe mit SIGTERM-ignorierendem Kind ==\n");
    QTemporaryDir temporary;
    CHECK(temporary.isValid(), "Prozesstest-Verzeichnis");
    if (!temporary.isValid())
        return;
    const QString pidPath = temporary.path() + QStringLiteral("/child.pid");
    const QString script = QStringLiteral(
        "#!/bin/bash\n"
        "trap '' TERM\n"
        "sleep 1000 &\n"
        "child=$!\n"
        "printf '%s\\n' \"$child\" > '%1'\n"
        "trap 'exit 0' TERM\n"
        "wait \"$child\"\n").arg(pidPath);
    Editor *editor = newDoc(window, script);
    editor->lang = QStringLiteral("Bash");
    window.applyLexer(editor, editor->lang);
    window.runEnabled = true;
    window.runContainer = false;
    window.actRun->setEnabled(true);
    window.actRun->trigger();
    const bool started = waitFor([&] {
        return QFileInfo::exists(pidPath) && QFileInfo(pidPath).size() > 0;
    }, 6000);
    CHECK(started, "Elternprozess und Kind gestartet");
    if (!started) {
        window.actRunStop->trigger();
        (void)waitFor([&] {
            return !window.runStopRequested && window.actRun->isEnabled();
        }, 4000);
        return;
    }
    const qint64 child = readBytes(pidPath).trimmed().toLongLong();
    CHECK(child > 0, "Kind-PID gelesen");
    CHECK(processIgnoresSignal(child, SIGTERM),
          "Kind ignores SIGTERM nachweislich; SIGKILL-Escalation ist erforderlich");
    QElapsedTimer timer;
    timer.start();
    window.actRunStop->trigger();
    const qint64 stopMs = timer.elapsed();
    CHECK(stopMs < 100, "Stoppen der Prozessgruppe blockiert die UI nicht");
    const bool gone = waitFor([child] { return processGoneOrZombie(child); }, 3000);
    CHECK(gone, "SIGTERM-ignorierendes Kind wird per Gruppen-SIGKILL beendet");
    if (!gone)
        (void)::kill(static_cast<pid_t>(child), SIGKILL);
    const bool stopFinished = waitFor([&] {
        return !window.runStopRequested && window.actRun->isEnabled();
    }, 4000);
    CHECK(stopFinished
              && (!window.runProc || window.runProc->state() == QProcess::NotRunning),
          "direkter Runner-Prozess ist nach asynchronem Stoppen beendet");
}

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("NppLX-focused-test"));
    QApplication::setOrganizationName(QStringLiteral("NppLX-focused-test"));
    QTemporaryDir settingsDir;
    if (!settingsDir.isValid())
        return 2;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir.path());
    QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, settingsDir.path());
    const QString root = QDir::cleanPath(QFileInfo(QString::fromUtf8(__FILE__)).absolutePath()
                                         + QStringLiteral("/.."));

    testRealPacks(root);
    testInvalidPacks(root);
    MainWindow window;
    window.show();
    QCoreApplication::processEvents();
    testRegexAndUnicode(window);
    testCommentsAndShortcuts(window);
    testModalKeyboard(window);
    testEolAndBom(window);
    testPdfSymlink();
    testProcessTree(window);

    for (Editor *editor : window.editors)
        editor->setModified(false);
    window.findTimer->stop();
    window.findState.reset();
    const qint64 shutdownPid = window.runStopPid;
    window.actRunStop->trigger();
    const bool shutdownStopped = waitFor([&] {
        return !window.runStopRequested
               && (!window.runProc || window.runProc->state() == QProcess::NotRunning)
               && window.runStopPid == 0;
    }, 4000);
    CHECK(shutdownStopped && processGoneOrZombie(shutdownPid),
          "Fokus-Shutdown hinterlaesst keinen laufenden OS-Prozess");
    window.closeAll();
    QCoreApplication::processEvents();
    printf("\n==== FOCUSED: %d Checks, %d Fehler ====\n", checks, failures);
    return failures ? 1 : 0;
}
