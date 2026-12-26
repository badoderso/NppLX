// NppLX regression, security and performance tests (offscreen).
#define main npplx_app_main
#define protected public
#include "../main.cpp"
#undef main
#undef protected

#include <QElapsedTimer>
#include <QEventLoop>
#include <QThread>
#include <QTimer>
#include <sys/resource.h>

static int failures = 0;
static int checks = 0;

#define CHECK(cond, msg) do { \
    ++checks; \
    if (!(cond)) { ++failures; \
        printf("FAIL [%s:%d]: %s\n", __FILE__, __LINE__, msg); } \
    else { printf("ok   %s\n", msg); } \
} while (0)

static bool waitFor(const std::function<bool()> &cond, int timeoutMs = 15000)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < timeoutMs) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
        if (cond())
            return true;
        QThread::msleep(10);
    }
    return cond();
}

static Editor *newDoc(MainWindow &w, const QString &text)
{
    w.newDocument();
    Editor *ed = w.currentEditor();
    ed->setText(text);
    ed->setModified(false);
    ed->setSelection(0, 0, 0, 0);
    return ed;
}

static void resetDialog(FindReplaceDialog *dlg, const QString &pattern,
                        const QString &replacement, bool regex = false,
                        bool selection = false)
{
    dlg->resetSearchRange();
    dlg->editFind->setText(pattern);
    dlg->editReplace->setText(replacement);
    dlg->checkCase->setChecked(false);
    dlg->checkWord->setChecked(false);
    dlg->checkRegex->setChecked(regex);
    dlg->checkHighlight->setChecked(false);
    dlg->checkSelection->setChecked(selection);
    dlg->resetSearchRange();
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

static void testLineOperations(MainWindow &w)
{
    printf("== Regression: Zeilenoperationen ==\n");
    Editor *ed = newDoc(w, QStringLiteral("beta\nalpha\nbeta\n"));
    w.uniqueLines();
    CHECK(ed->text() == QStringLiteral("beta\nalpha\n"),
          "uniqueLines erhaelt erste Vorkommen und Reihenfolge");

    ed = newDoc(w, QStringLiteral("alpha   \nbeta   \ngamma"));
    ed->setSelection(0, 0, 1, 0);
    w.trimTrailing();
    CHECK(ed->text() == QStringLiteral("alpha\nbeta   \ngamma"),
          "Auswahlende Spalte 0 schliesst Folgezeile nicht ein");

    ed = newDoc(w, QStringLiteral("b\na\nA\n"));
    w.sortLinesAsc();
    CHECK(ed->text() == QStringLiteral("a\nA\nb\n"),
          "Sortierung ist stabil und erhaelt finales EOL");

    ed = newDoc(w, QStringLiteral("a\n\n \nb\n"));
    w.removeEmptyLines();
    CHECK(ed->text() == QStringLiteral("a\n \nb\n"),
          "removeEmptyLines entfernt nur wirklich leere Zeilen");
    ed->setSelection(0, 0, 0, 0);
    w.removeBlankLines();
    CHECK(ed->text() == QStringLiteral("a\nb\n"),
          "removeBlankLines entfernt auch Whitespace-Zeilen");

    QStringList manyLines;
    for (int i = 0; i < 10; ++i)
        manyLines.append(QStringLiteral("Zeile %1").arg(i));
    ed = newDoc(w, manyLines.join(QLatin1Char('\n')));
    w.numberLines();
    CHECK(ed->text().contains(QStringLiteral("1. Zeile 0"))
              && ed->text().contains(QStringLiteral("10. Zeile 9"))
              && ed->lines() == 10,
          "numberLines nummeriert alle Zeilen mit alignierter Breite");

    ed = newDoc(w, QStringLiteral("a\nb\nc"));
    w.joinLines();
    CHECK(ed->text() == QStringLiteral("a b c"), "joinLines verbindet mit Leerzeichen");

    ed = newDoc(w, QStringLiteral("a\nb\nc"));
    ed->setSelection(0, 0, 1, 0);
    w.duplicateLine();
    CHECK(ed->text() == QStringLiteral("a\na\nb\nc"),
          "duplicateLine dupliziert nur die ausgewaehlte Zeile");

    ed = newDoc(w, QStringLiteral("a\nb\nc"));
    ed->setSelection(0, 0, 1, 0);
    w.deleteLine();
    CHECK(ed->text() == QStringLiteral("b\nc"),
          "deleteLine loescht nur die ausgewaehlte Zeile");

    ed = newDoc(w, QStringLiteral("<p>Hi</p>"));
    w.applyLexer(ed, QStringLiteral("HTML"));
    w.toggleLineComment();
    CHECK(ed->text() == QStringLiteral("<!-- <p>Hi</p> -->"),
          "HTML-Kommentar erhaelt Start und Ende");
    w.toggleLineComment();
    CHECK(ed->text() == QStringLiteral("<p>Hi</p>"),
          "HTML-Kommentar laesst sich vollstaendig entfernen");

    CHECK(MainWindow::convertCaseText(QStringLiteral("hELLO wORLD. fOO"), 3)
              == QStringLiteral("Hello world. Foo"),
          "Sentence Case behandelt Satzgrenzen");
    CHECK(MainWindow::convertCaseText(QStringLiteral("AbC"), 4)
              == QStringLiteral("aBc"),
          "Invert Case kehrt Gross-/Kleinschreibung um");
    CHECK(MainWindow::convertCaseText(QStringLiteral("hello-world"), 2)
              == QStringLiteral("Hello-World"),
          "Title Case behandelt Bindestriche als Wortgrenze");
}

static void testSearch(MainWindow &w, FindReplaceDialog *dlg)
{
    printf("== Regression: Suchen und Ersetzen ==\n");
    Editor *ed = newDoc(w, QStringLiteral("ä foo ä foo"));
    ed->setSelection(0, 0, 0, 1);
    const QString selection = ed->selectedText();
    CHECK(w.countMatches(ed, QStringLiteral("foo"), false, false, false) == 2,
          "Unicode-Suche findet alle Treffer");
    CHECK(ed->selectedText() == selection,
          "Trefferzaehlung veraendert die Auswahl nicht");

    ed = newDoc(w, QStringLiteral("ab"));
    QElapsedTimer timer;
    timer.start();
    const int emptyCount = w.countMatches(ed, QStringLiteral("x*"), true, false, false);
    CHECK(emptyCount == 3, "Leere Regex-Treffer inklusive Dateiende werden genau einmal gezaehlt");
    CHECK(timer.elapsed() < 1000, "Leere Regex-Zaehlung terminiert schnell");

    ed = newDoc(w, QStringLiteral("ab"));
    resetDialog(dlg, QStringLiteral("x*"), QStringLiteral("-"), true);
    timer.start();
    dlg->replaceAll();
    CHECK(ed->text() == QStringLiteral("-a-b-"),
          "Replace All behandelt leere Regex-Treffer korrekt");
    CHECK(timer.elapsed() < 1000, "Replace All mit leeren Treffern haengt nicht");

    ed = newDoc(w, QStringLiteral("foo"));
    resetDialog(dlg, QStringLiteral("foo"), QStringLiteral("\\1"), false);
    dlg->replaceAll();
    CHECK(ed->text() == QStringLiteral("\\1"),
          "Literal Replacement interpretiert \\1 nicht als Gruppe");

    ed = newDoc(w, QStringLiteral("foo123"));
    resetDialog(dlg, QStringLiteral("([a-z]+)([0-9]+)"),
                QStringLiteral("\\2-\\1"), true);
    dlg->replaceAll();
    CHECK(ed->text() == QStringLiteral("123-foo"),
          "Regex Replacement expandiert Capture-Gruppen");

    ed = newDoc(w, QStringLiteral("ä foo\nfoo\n"));
    ed->setSelection(0, 0, 0, 5);
    resetDialog(dlg, QStringLiteral("foo"), QStringLiteral("föö"), false, true);
    dlg->replaceAll();
    CHECK(ed->text() == QStringLiteral("ä föö\nfoo\n"),
          "Replace in Selection bleibt bei Unicode in der Auswahl");

    ed->setSelection(0, 0, 0, 0);
    const QString beforeNoSelection = ed->text();
    resetDialog(dlg, QStringLiteral("foo"), QStringLiteral("X"), false, true);
    dlg->replaceAll();
    CHECK(ed->text() == beforeNoSelection,
          "Replace in Selection ohne Auswahl veraendert nichts");

    ed = newDoc(w, QStringLiteral("foo bar"));
    ed->setSelection(0, 0, 0, 3);
    resetDialog(dlg, QStringLiteral("foo"), QStringLiteral("X"));
    dlg->replaceOne();
    CHECK(ed->text() == QStringLiteral("X bar"),
          "Replace One ersetzt eine manuell selektierte Fundstelle");

    ed = newDoc(w, QStringLiteral("Foo bar"));
    ed->setSelection(0, 0, 0, 3);
    resetDialog(dlg, QStringLiteral("foo"), QStringLiteral("X"));
    dlg->replaceOne();
    CHECK(ed->text() == QStringLiteral("X bar"),
          "Replace One beachtet Case-insensitive Treffer in der Auswahl");

    ed = newDoc(w, QStringLiteral("foobar"));
    ed->setSelection(0, 0, 0, 3);
    resetDialog(dlg, QStringLiteral("foo"), QStringLiteral("X"));
    dlg->checkWord->setChecked(true);
    dlg->replaceOne();
    CHECK(ed->text() == QStringLiteral("foobar"),
          "Replace One ersetzt kein Teilwort bei Whole Word");

    ed = newDoc(w, QStringLiteral("foo bar foo"));
    ed->setCursorPosition(0, 11);
    resetDialog(dlg, QStringLiteral("foo"), QString());
    timer.start();
    CHECK(dlg->findFrom(true), "Rueckwaertssuche findet letzten Treffer");
    int line = -1, index = -1, lineTo = -1, indexTo = -1;
    ed->getSelection(&line, &index, &lineTo, &indexTo);
    CHECK(line == 0 && index == 8, "Rueckwaertssuche nutzt korrekte Character-Position");
    CHECK(dlg->findFrom(true), "Rueckwaertssuche findet vorherigen Treffer");
    ed->getSelection(&line, &index, &lineTo, &indexTo);
    CHECK(line == 0 && index == 0, "Rueckwaertssuche erreicht ersten Treffer");
    CHECK(!dlg->findFrom(true), "Rueckwaertssuche endet ohneweiteren Treffer");
    CHECK(timer.elapsed() < 1000, "Rueckwaertssuche hat keine Wiederholschleife");

    ed = newDoc(w, QStringLiteral("foo\nbar\nfoo"));
    ed->selectAll(true);
    resetDialog(dlg, QStringLiteral("foo"), QString(), false, true);
    timer.start();
    CHECK(dlg->findFrom(true), "Auswahl-Rueckwaertssuche findet letzten Treffer");
    CHECK(dlg->findFrom(true), "Auswahl-Rueckwaertssuche findet ersten Treffer");
    CHECK(!dlg->findFrom(true), "Auswahl-Rueckwaertssuche terminiert am Bereichsanfang");
    CHECK(timer.elapsed() < 1000, "Auswahl-Rueckwaertssuche bleibt unter einer Sekunde");

    ed = newDoc(w, QStringLiteral("ä foo"));
    resetDialog(dlg, QStringLiteral("foo"), QString());
    w.findAllInDocument();
    QTreeWidgetItem *root = w.resultsTree->topLevelItem(0);
    CHECK(root && root->childCount() == 1, "Find All erzeugt genau einen Unicode-Treffer");
    QTreeWidgetItem *hit = root ? root->child(0) : nullptr;
    Editor *other = newDoc(w, QStringLiteral("anderes Dokument"));
    CHECK(w.currentEditor() == other, "Vor Sprung wurde der Tab gewechselt");
    if (hit)
        emit w.resultsTree->itemActivated(hit, 0);
    CHECK(w.currentEditor() == ed, "Find All springt in das urspruengliche Dokument");
    CHECK(ed->selectedText() == QStringLiteral("foo"),
          "Find All selektiert den Treffer an der exakten Unicode-Spalte");
}

static void testEncodingAndSaving(MainWindow &w)
{
    printf("== Regression: Speichern und Codierung ==\n");
    Editor *first = newDoc(w, QStringLiteral("erster"));
    Editor *second = newDoc(w, QStringLiteral("zweiter"));
    CHECK(first->baseName() != second->baseName(),
          "Unbenannte Dokumente haben eindeutige Namen");
    const QString targetA = QStringLiteral("/tmp/npplx_regression_target_a.txt");
    CHECK(w.writeEditor(first, targetA), "Save As schreibzt nicht-current Editor");
    CHECK(first->filepath == targetA && w.currentEditor() == second,
          "Save As wechselt weder Dokument noch aktiven Tab");
    CHECK(readBytes(targetA) == QByteArray("erster"),
          "Save As schreibt den Inhalt des richtigen Editors");
    QFile::remove(targetA);

    const QString ansiPath = QStringLiteral("/tmp/npplx_regression_ansi.txt");
    QFile::remove(ansiPath);
    Editor *ed = newDoc(w, QStringLiteral("Euro €"));
    ed->filepath = ansiPath;
    ed->encoding = QStringLiteral("ansi");
    ed->setModified(true);
    CHECK(!w.writeEditor(ed), "ANSI speichert nicht darstellbare Zeichen nicht still");
    CHECK(ed->isModified() && !QFile::exists(ansiPath),
          "ANSI-Fehler erhaelt Modified-Flag und Originaldatei");
    ed->filepath.clear();
    ed->setModified(false);

    const QString atomicPath = QStringLiteral("/tmp/npplx_regression_atomic.txt");
    CHECK(writeBytes(atomicPath, QByteArray("original\n")),
          "Atomaritätstest-Datei wurde angelegt");
    ed = newDoc(w, QString(4096, QLatin1Char('x')));
    ed->filepath = atomicPath;
    ed->encoding = QStringLiteral("utf-8");
    ed->setModified(true);
    rlimit oldLimit {};
    const bool gotLimit = ::getrlimit(RLIMIT_FSIZE, &oldLimit) == 0;
    rlimit limited = oldLimit;
    limited.rlim_cur = 16;
    void (*oldHandler)(int) = ::signal(SIGXFSZ, SIG_IGN);
    const bool limitedOk = gotLimit && ::setrlimit(RLIMIT_FSIZE, &limited) == 0;
    bool writeResult = true;
    if (limitedOk)
        writeResult = w.writeEditor(ed);
    if (gotLimit)
        (void)::setrlimit(RLIMIT_FSIZE, &oldLimit);
    ::signal(SIGXFSZ, oldHandler);
    CHECK(limitedOk, "Dateigroessenlimit fuer Schreibfehlertest konnte gesetzt werden");
    CHECK(!writeResult, "Schreibfehler wird als Fehler gemeldet");
    CHECK(ed->isModified(), "Schreibfehler loescht Modified-Flag nicht");
    CHECK(readBytes(atomicPath) == QByteArray("original\n"),
          "Atomares Speichern erhaelt Original bei Schreibfehler");
    QFile::remove(atomicPath);
    ed->filepath.clear();
    ed->setModified(false);

    struct EncodingCase {
        const char *path;
        const char *encoding;
        QByteArray bytes;
        QString text;
    };
    QByteArray utf8Bom("\xEF\xBB\xBF", 3);
    utf8Bom += QStringLiteral("Ä\n").toUtf8();
    QByteArray utf16Le("\xFF\xFE", 2);
    utf16Le.append('\xC4').append('\x00').append('\x0A').append('\x00');
    QByteArray utf16Be("\xFE\xFF", 2);
    utf16Be.append('\x00').append('\xC4').append('\x00').append('\x0A');
    const QVector<EncodingCase> cases = {
        {"/tmp/npplx_regression_utf8bom.txt", "utf-8-bom", utf8Bom, QStringLiteral("Ä\n")},
        {"/tmp/npplx_regression_utf16le.txt", "utf-16-le", utf16Le, QStringLiteral("Ä\n")},
        {"/tmp/npplx_regression_utf16be.txt", "utf-16-be", utf16Be, QStringLiteral("Ä\n")},
        {"/tmp/npplx_regression_crlf.txt", "utf-8", QByteArray("a\r\nb\r\n"), QStringLiteral("a\r\nb\r\n")},
    };
    for (const EncodingCase &item : cases) {
        const QString path = QString::fromLatin1(item.path);
        CHECK(writeBytes(path, item.bytes), item.path);
        w.openFile(path);
        ed = w.currentEditor();
        CHECK(ed->encoding == QLatin1String(item.encoding), item.encoding);
        CHECK(ed->text() == item.text, item.path);
        CHECK(w.writeEditor(ed), item.path);
        CHECK(readBytes(path) == item.bytes, item.path);
        if (qstrcmp(item.path, "/tmp/npplx_regression_crlf.txt") == 0)
            CHECK(ed->eolMode() == QsciScintilla::EolWindows, "CRLF-Modus wurde erkannt");
        QFile::remove(path);
    }

    struct UnicodeRoundTrip {
        const char *path;
        QByteArray bytes;
        QString text;
        const char *encoding;
        bool warning;
    };
    const QString nonBmpText = QString::fromUtf8("A\xF0\x9F\x98\x80");
    const QString asciiText = QStringLiteral("Hi");
    const QVector<UnicodeRoundTrip> unicodeCases = {
        {"/tmp/npplx_regression_utf32le.txt",
         QByteArray("\xFF\xFE\x00\x00\x41\x00\x00\x00\x00\xF6\x01\x00", 12),
         nonBmpText, "utf-32-le", false},
        {"/tmp/npplx_regression_utf32be.txt",
         QByteArray("\x00\x00\xFE\xFF\x00\x00\x00\x41\x00\x01\xF6\x00", 12),
         nonBmpText, "utf-32-be", false},
        {"/tmp/npplx_regression_utf32le_nobom.txt",
         QByteArray("\x48\x00\x00\x00\x69\x00\x00\x00", 8),
         asciiText, "utf-32-le-nobom", true},
        {"/tmp/npplx_regression_utf32be_nobom.txt",
         QByteArray("\x00\x00\x00\x48\x00\x00\x00\x69", 8),
         asciiText, "utf-32-be-nobom", true},
        {"/tmp/npplx_regression_utf16le_nobom.txt",
         QByteArray("\x48\x00\x69\x00", 4),
         asciiText, "utf-16-le-nobom", true},
        {"/tmp/npplx_regression_utf16be_nobom.txt",
         QByteArray("\x00\x48\x00\x69", 4),
         asciiText, "utf-16-be-nobom", true},
    };
    for (const UnicodeRoundTrip &item : unicodeCases) {
        QString encoding;
        bool warning = false;
        const QString decoded = decodeTextBytes(item.bytes, &encoding, &warning);
        CHECK(decoded == item.text && encoding == QLatin1String(item.encoding),
              item.path);
        CHECK(warning == item.warning, item.path);
        Editor *roundTrip = newDoc(w, decoded);
        roundTrip->encoding = encoding;
        const QString path = QString::fromLatin1(item.path);
        CHECK(w.writeEditor(roundTrip, path), item.path);
        CHECK(readBytes(path) == item.bytes, item.path);
        QFile::remove(path);
        roundTrip->filepath.clear();
        roundTrip->setModified(false);
    }

#ifdef Q_OS_UNIX
    QTemporaryDir symlinkDir;
    CHECK(symlinkDir.isValid(), "isoliertes Symlink-Testverzeichnis erzeugt");
    if (symlinkDir.isValid()) {
        const QString target = symlinkDir.path() + QStringLiteral("/target.txt");
        const QString link = symlinkDir.path() + QStringLiteral("/link.txt");
        CHECK(writeBytes(target, QByteArray("original\n")), "Symlink-Ziel angelegt");
        CHECK(::symlink(target.toUtf8().constData(), link.toUtf8().constData()) == 0,
              "Symbolischer Link angelegt");
        w.openFile(target);
        const int tabsBeforeLink = w.tabs->count();
        w.openFile(link);
        CHECK(w.tabs->count() == tabsBeforeLink,
              "Datei und Symlink werden als dasselbe Dokument erkannt");
        CHECK(w.currentEditor()->filepath == QFileInfo(target).canonicalFilePath(),
              "Geoeffneter Symlink wird auf sein kanonisches Ziel aufgeloest");
        Editor *linked = newDoc(w, QStringLiteral("verifiziert"));
        linked->setModified(true);
        CHECK(!w.writeEditor(linked, link),
              "Save As ueberschreibt keinen symbolischen Link");
        CHECK(linked->isModified() && readBytes(target) == QByteArray("original\n"),
              "Abgelehnter Symlink-Speicherzugriff erhaelt Ziel und Modified-Flag");
        CHECK(QFileInfo(link).isSymLink(), "Abgelehnter Speicherzugriff entfernt den Link nicht");
        w.openFile(target);
        linked = w.currentEditor();
        linked->setText(QStringLiteral("veraendert"));
        linked->setModified(true);
        CHECK(w.writeEditor(linked), "Kanonisches regelmaessiges Ziel bleibt speicherbar");
        CHECK(readBytes(target) == QByteArray("veraendert"),
              "Speichern nach Symlink-Aufloesung schreibt das Ziel");
    }
#endif

    const QString hugePath = QStringLiteral("/tmp/npplx_regression_huge.txt");
    QFile huge(hugePath);
    CHECK(huge.open(QIODevice::WriteOnly | QIODevice::Truncate)
              && huge.resize(MaxFileBytes + 1),
          "Sparse-Datei ueber dem Limit wurde angelegt");
    huge.close();
    const int tabsBefore = w.tabs->count();
    QElapsedTimer timer;
    timer.start();
    w.openFile(hugePath);
    CHECK(w.tabs->count() == tabsBefore, "Uebergrosse Datei wird ohne Tab geoeffnet abgelehnt");
    CHECK(timer.elapsed() < 1000, "Groessenlimit wird ohne grosses readAll geprueft");
    QFile::remove(hugePath);
}

static void testMarkdown()
{
    printf("== Regression: Markdown und PDF ==\n");
    CHECK(mdCss().contains(QLatin1Char('\n')) && !mdCss().contains(QStringLiteral("\\n")),
          "PDF-CSS enthaelt echte Newlines statt literal \\n");
    const Theme darkTheme = themeByKey(QStringLiteral("dark"));
    const Chrome darkChrome = chromeFor(darkTheme);
    const QString preview = mdPreviewCss(darkTheme);
    CHECK(preview.contains(QLatin1Char('\n')) && !preview.contains(QStringLiteral("\\n")),
          "Preview-CSS enthaelt echte Newlines");
    CHECK(!preview.contains(QRegularExpression(QStringLiteral("%[1-8]")))
              && preview.contains(darkTheme.bg.name())
              && preview.contains(darkChrome.table.name()),
          "Preview-CSS-Platzhalter und Theme-Farben sind aufgeloest");

    const QString blocked = markdownToHtml(QStringLiteral("[klick](file:///etc/passwd)"));
    CHECK(blocked.contains(QStringLiteral("Link blockiert"))
              && !blocked.contains(QStringLiteral("href=\"file:")),
          "file:-Links werden nicht als klickbare Links ausgegeben");
    const QString links = markdownToHtml(
        QStringLiteral("[l](https://a/_b_/c)\n\nhttps://a/_d_/e"));
    CHECK(links.contains(QStringLiteral("href=\"https://a/_b_/c\""))
              && links.contains(QStringLiteral("href=\"https://a/_d_/e\"")),
          "Emphasis veraendert URLs in manuellen und automatischen Links nicht");
    const QString raw = markdownToHtml(QStringLiteral("<script>alert(1)</script>"));
    CHECK(raw.contains(QStringLiteral("&lt;script&gt;"))
              && !raw.contains(QStringLiteral("<script>")),
          "Rohe HTML-Tags werden escaped");
    const QString code = markdownToHtml(QStringLiteral("`[x](file:///etc)`"));
    CHECK(code.contains(QStringLiteral("<code>"))
              && !code.contains(QStringLiteral("href=\"file:")),
          "Code-Spans bleiben vor Link-Verarbeitung geschuetzt");
    const QString collision = markdownToHtml(
        QStringLiteral("[l](https://example.com) \x01HF0\x02"));
    CHECK(collision.count(QStringLiteral("<a href=")) == 1
              && collision.contains(QStringLiteral("\uFFFDHF0\uFFFD")),
          "Markdown-Platzhalter kollidieren nicht mit Steuerzeichen im Nutztext");

    const QString pdfPath = QStringLiteral("/tmp/npplx_regression.pdf");
    QString error;
    CHECK(writePdfFromHtml(markdownToHtml(QStringLiteral("# Titel")), mdCss(),
                           pdfPath, &error),
          "PDF-Export erfolgreich");
    CHECK(readBytes(pdfPath).startsWith("%PDF-") && QFileInfo(pdfPath).size() > 100,
          "PDF besitzt Signatur und nutzbare Groesse");
    QFile::remove(pdfPath);
    QTemporaryDir temp;
    error.clear();
    CHECK(!writePdfFromHtml(QStringLiteral("<p>x</p>"), QString(),
                            temp.path() + QStringLiteral("/missing/out.pdf"), &error)
              && !error.isEmpty(),
          "PDF-Fehler wird trotz nicht vorhandenem Ziel gemeldet");
}

static void testFindInFiles(MainWindow &w)
{
    printf("== Regression: Reaktionsfaehige Dateisuche ==\n");
    QTemporaryDir hiddenDir;
    CHECK(writeBytes(hiddenDir.path() + QStringLiteral("/.env"),
                     QByteArray("needle42\n")),
          "Hidden-Testdatei angelegt");
    w.runFindInFiles(QStringLiteral("needle[0-9]+"), hiddenDir.path(),
                     QStringLiteral("*"), false, true, true);
    CHECK(waitFor([&] { return !w.findState; }), "Hidden-Dateisuche abgeschlossen");
    bool hiddenFound = false;
    for (int i = 0; i < w.resultsTree->topLevelItemCount(); ++i) {
        const QString path = w.resultsTree->topLevelItem(i)->data(0, Qt::UserRole).toString();
        if (path.endsWith(QStringLiteral(".env")))
            hiddenFound = true;
    }
    CHECK(hiddenFound, "Dateisuche findet Hidden Files und Regex-Treffer");

    QTemporaryDir corpus;
    for (int file = 0; file < 300; ++file) {
        QByteArray content;
        for (int line = 0; line < 1000; ++line)
            content += "text\n";
        CHECK(writeBytes(corpus.path() + QStringLiteral("/file%1.txt").arg(file), content),
              "Lastdatei angelegt");
    }
    CHECK(writeBytes(corpus.path() + QStringLiteral("/target.txt"),
                     QByteArray("needle42\n")),
          "Zieldatei am Ende der Last angelegt");
    QElapsedTimer timer;
    timer.start();
    w.runFindInFiles(QStringLiteral("needle42"), corpus.path(),
                     QStringLiteral("*.txt"), false, true);
    const qint64 startMs = timer.elapsed();
    int ticks = 0;
    QTimer ticker;
    ticker.setInterval(5);
    QObject::connect(&ticker, &QTimer::timeout, [&ticks] { ++ticks; });
    ticker.start();
    const bool done = waitFor([&] { return !w.findState; }, 20000);
    ticker.stop();
    printf("info: Dateisuche Start=%lld ms, Event-Ticks=%d\n",
           static_cast<long long>(startMs), ticks);
    CHECK(startMs < 250, "Dateisuche blockiert den Aufruf nicht laenger als 250 ms");
    CHECK(done, "Grosse Dateisuche abgeschlossen innerhalb 20 s");
    CHECK(ticks > 0, "Event Loop bleibt waehrend der Dateisuche reaktionsfaehig");
    CHECK(w.resultsHeader->text().contains(QStringLiteral("abgeschlossen")),
          "Dateisuche meldet Abschluss statt stillem Abbruch");

    QTemporaryDir limitDir;
    QByteArray hits;
    for (int i = 0; i < 600; ++i)
        hits += "hit\n";
    CHECK(writeBytes(limitDir.path() + QStringLiteral("/hits.txt"), hits),
          "Trefferlimit-Datei angelegt");
    w.runFindInFiles(QStringLiteral("hit"), limitDir.path(),
                     QStringLiteral("*"), false, false);
    CHECK(waitFor([&] { return !w.findState; }), "Trefferlimit-Suche abgeschlossen");
    CHECK(w.resultsHeader->text().contains(QStringLiteral("Trefferlimit 500")),
          "Trefferlimit wird ausdruecklich gemeldet");

    w.runFindInFiles(QStringLiteral("["), limitDir.path(),
                     QStringLiteral("*"), false, false, true);
    CHECK(!w.findState, "Ungueltige Regex startet keine Hintergrund suche");
    CHECK(w.statusBar()->currentMessage().contains(QStringLiteral("Ungültiger")),
          "Ungueltige Regex wird verstaendlich gemeldet");
}

static void testRunnerSecurity(MainWindow &w)
{
    printf("== Regression: Runner-Sicherheit und Prozessende ==\n");
    w.runEnabled = true;
    w.runContainer = false;

    QTemporaryDir noDocker;
    const QString marker = noDocker.path() + QStringLiteral("/local-fallback.txt");
    Editor *ed = newDoc(w, QStringLiteral(
        "open(%1, 'w').write('x')\n").arg(QStringLiteral("'%1'").arg(marker)));
    ed->lang = QStringLiteral("Python");
    w.applyLexer(ed, ed->lang);
    w.runContainer = true;
    const QString python = QStandardPaths::findExecutable(QStringLiteral("python3"));
    CHECK(!python.isEmpty()
              && QFile::link(python, noDocker.path() + QStringLiteral("/python3")),
          "Python bleibt ohne Docker ausführbar; ein lokaler Fallback wäre sichtbar");
    const QByteArray oldPath = qgetenv("PATH");
    qputenv("PATH", noDocker.path().toUtf8());
    w.actRun->setEnabled(true);
    w.actRun->trigger();
    qputenv("PATH", oldPath);
    CHECK(!QFile::exists(marker), "Fehlendes Docker fallen nicht auf lokale Ausfuehrung zurueck");
    CHECK(!w.runProc || w.runProc->state() == QProcess::NotRunning,
          "Docker-Fehlschlag startet keinen lokalen Prozess");
    CHECK(w.statusBar()->currentMessage().contains(QStringLiteral("Docker")),
          "Docker-Fehlschlag wird ausdruecklich gemeldet");
    w.runContainer = false;

    QTemporaryDir javaDir;
    const QString javaPath = javaDir.path() + QStringLiteral("/X; touch PWNED;.java");
    CHECK(writeBytes(javaPath, QByteArray("class X {}\n")), "Java-Angriffstestdatei angelegt");
    const QString injected = javaDir.path() + QStringLiteral("/PWNED");
    w.openFile(javaPath);
    ed = w.currentEditor();
    w.actRun->setEnabled(true);
    w.actRun->trigger();
    CHECK(!QFile::exists(injected), "Java-Dateiname ermoeglicht keine Shell-Injection");
    CHECK(!w.runProc || w.runProc->state() == QProcess::NotRunning,
          "Ungueltiger Java-Klassenname startet keinen Compiler");
    CHECK(w.statusBar()->currentMessage().contains(QStringLiteral("Java-Dateiname")),
          "Ungueltiger Java-Klassenname wird verstaendlich abgelehnt");

    QTemporaryDir cDir;
    const QString cPath = cDir.path() + QStringLiteral("/main.c");
    const QByteArray cSource =
        "#include <stdio.h>\nint main(){puts(\"C_TEMP_OK\");return 0;}\n";
    CHECK(writeBytes(cPath, cSource), "C-Testdatei angelegt");
    w.openFile(cPath);
    ed = w.currentEditor();
    w.actRun->setEnabled(true);
    w.actRun->trigger();
    CHECK(waitFor([&] {
        return w.outView->toPlainText().contains(QStringLiteral("C_TEMP_OK"))
               && w.runProc && w.runProc->state() == QProcess::NotRunning;
    }, 20000), "C-Quelltext läuft aus isolierter Pufferkopie");
    CHECK(!QFile::exists(cDir.path() + QStringLiteral("/a.out")),
          "Compiler-Artefakt erscheint nicht im Quellverzeichnis");
    CHECK(readBytes(cPath) == cSource, "Runner veraendert die Quelldatei nicht");
    CHECK(w.runTempDir && w.runTempDir->path() != cDir.path(),
          "Runner verwendet ein eigenes temporäres Verzeichnis");

    ed = newDoc(w, QStringLiteral(
        "import subprocess, time\n"
        "p = subprocess.Popen(['sleep', '60'])\n"
        "print(f'CHILD_PID={p.pid}', flush=True)\n"
        "time.sleep(60)\n"));
    ed->lang = QStringLiteral("Python");
    w.applyLexer(ed, ed->lang);
    w.actRun->setEnabled(true);
    w.actRun->trigger();
    CHECK(waitFor([&] {
        return w.outView->toPlainText().contains(QStringLiteral("CHILD_PID="));
    }, 10000), "Kindprozess wurde gestartet und gemeldet");
    const QString output = w.outView->toPlainText();
    const QRegularExpression pidRe(QStringLiteral("CHILD_PID=(\\d+)"));
    const QRegularExpressionMatch pidMatch = pidRe.match(output);
    CHECK(pidMatch.hasMatch(), "Kind-PID ist auswertbar");
    const pid_t childPid = static_cast<pid_t>(pidMatch.captured(1).toLong());
    bool childStopped = false;
    if (childPid > 0) {
        w.actRunStop->trigger();
        childStopped = waitFor([&] { return processGoneOrZombie(childPid); }, 3000);
        if (!childStopped)
            (void)::kill(childPid, SIGKILL);
    } else {
        w.actRunStop->trigger();
    }
    CHECK(childPid > 0 && childStopped, "Stoppen beendet auch den Kindprozess");
    CHECK(waitFor([&] { return !w.runStopRequested && w.actRun->isEnabled(); }, 4000),
          "Asynchroner Stopp gibt die Ausführung erst nach Prozessende frei");

    ed = newDoc(w, QStringLiteral(
        "import subprocess\n"
        "p = subprocess.Popen(['sleep', '60'])\n"
        "print(f'ORPHAN_PID={p.pid}', flush=True)\n"));
    ed->lang = QStringLiteral("Python");
    w.applyLexer(ed, ed->lang);
    w.actRun->setEnabled(true);
    w.actRun->trigger();
    CHECK(waitFor([&] {
        return w.outView->toPlainText().contains(QStringLiteral("ORPHAN_PID="));
    }, 10000), "Elternprozess mit zurückbleibendem Kind wurde gestartet");
    const QRegularExpression orphanRe(QStringLiteral("ORPHAN_PID=(\\d+)"));
    const QRegularExpressionMatch orphanMatch = orphanRe.match(w.outView->toPlainText());
    CHECK(orphanMatch.hasMatch(), "PID des zurückbleibenden Kindes ist auswertbar");
    const pid_t orphanPid = static_cast<pid_t>(orphanMatch.captured(1).toLong());
    bool orphanStopped = false;
    if (orphanPid > 0) {
        orphanStopped = waitFor([&] {
            return processGoneOrZombie(orphanPid) && !w.runStopRequested
                   && w.runStopPid == 0;
        }, 4000);
        if (!orphanStopped)
            (void)::kill(orphanPid, SIGKILL);
    }
    CHECK(orphanPid > 0 && orphanStopped && w.runStopPid == 0,
          "Nach Elpendentode wird die Restgruppe gestoppt und ihre PGID verworfen");

    ed = newDoc(w, QStringLiteral(
        "import signal, time\n"
        "signal.signal(signal.SIGTERM, signal.SIG_IGN)\n"
        "print('STOP_READY', flush=True)\n"
        "time.sleep(60)\n"));
    ed->lang = QStringLiteral("Python");
    w.applyLexer(ed, ed->lang);
    w.actRun->setEnabled(true);
    w.actRun->trigger();
    CHECK(waitFor([&] {
        return w.outView->toPlainText().contains(QStringLiteral("STOP_READY"));
    }, 10000), "SIGTERM-resistenter Prozess wurde gestartet");
    QElapsedTimer stopCallTimer;
    stopCallTimer.start();
    w.actRunStop->trigger();
    const qint64 stopCallMs = stopCallTimer.elapsed();
    CHECK(stopCallMs < 100, "Stoppen blockiert die UI nicht bis zum Kill-Timeout");
    CHECK(w.runStopRequested, "Stoppen läuft als asynchroner Zustand");
    CHECK(waitFor([&] { return !w.runStopRequested && w.actRun->isEnabled(); }, 4000),
          "SIGKILL-Escalation beendet den Prozess ohne blockierenden Wait");

    ed = newDoc(w, QStringLiteral("import time\ntime.sleep(60)\n"));
    ed->lang = QStringLiteral("Python");
    w.applyLexer(ed, ed->lang);
    w.runTimer->setInterval(150);
    QElapsedTimer timer;
    timer.start();
    w.actRun->setEnabled(true);
    w.actRun->trigger();
    const bool timedOut = waitFor([&] {
        return w.runProc && w.runProc->state() == QProcess::NotRunning
               && !w.runStopRequested && w.actRun->isEnabled()
               && w.outView->toPlainText().contains(QStringLiteral("abgebrochen"));
    }, 5000);
    w.runTimer->setInterval(RunTimeoutMs);
    CHECK(timedOut && timer.elapsed() < 5000,
          "Zeitlimit beendet eine Endlosschleife ohne Haengen");

    ed = newDoc(w, QStringLiteral(
        "import time\nprint('CLOSE_READY', flush=True)\ntime.sleep(60)\n"));
    ed->lang = QStringLiteral("Python");
    w.applyLexer(ed, ed->lang);
    for (Editor *openEditor : w.editors)
        openEditor->setModified(false);
    ed->setModified(true);
    w.actRun->setEnabled(true);
    w.actRun->trigger();
    CHECK(waitFor([&] {
        return w.outView->toPlainText().contains(QStringLiteral("CLOSE_READY"));
    }, 10000), "Prozess für asynchrones Fenster-Schliessen gestartet");
    int savePrompts = 0;
    QTimer promptTimer;
    promptTimer.setInterval(20);
    QObject::connect(&promptTimer, &QTimer::timeout, &w, [&] {
        QMessageBox *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        if (!box)
            return;
        ++savePrompts;
        for (QAbstractButton *button : box->buttons()) {
            if (box->buttonRole(button) == QMessageBox::DestructiveRole) {
                button->click();
                break;
            }
        }
    });
    promptTimer.start();
    const bool closeAccepted = w.close();
    CHECK(!closeAccepted && w.closeAfterRunStop,
          "Fenster-Schliessen wartet ohne blockierenden Wait auf den Runner");
    CHECK(waitFor([&] { return !w.isVisible() && !w.runStopRequested; }, 4000),
          "Fenster schliesst nach dem Prozessende automatisch");
    promptTimer.stop();
    CHECK(savePrompts == 1,
          "Verwerfen wird nach dem Runner-Stopp nicht erneut abgefragt");
    w.show();
    QCoreApplication::processEvents();
    CHECK(w.isVisible(), "Testfenster ist nach dem Schliesstest wieder sichtbar");

    for (Editor *openEditor : w.editors)
        openEditor->setModified(false);
    ed = newDoc(w, QStringLiteral("close-hash"));
    ed->setModified(true);
    savePrompts = 0;
    w.runStopRequested = true;
    promptTimer.start();
    const bool initialDeferredClose = w.close();
    CHECK(!initialDeferredClose && w.closeAfterRunStop && savePrompts == 1,
          "Initiale Close-Freigabe wird waehrend des Runner-Stopps gespeichert");
    ed->setText(QStringLiteral("close-hash mit neuer Eingabe"));
    ed->setModified(true);
    const bool changedDeferredClose = w.close();
    CHECK(!changedDeferredClose && savePrompts == 2,
          "Neue Eingabe nach der Close-Freigabe wird erneut abgefragt");
    w.runStopRequested = false;
    const bool finalDeferredClose = w.close();
    promptTimer.stop();
    CHECK(finalDeferredClose && savePrompts == 2 && !w.isVisible(),
          "Unveraenderter Inhalt wird nach der erneuten Freigabe nicht doppelt abgefragt");
    w.show();
    QCoreApplication::processEvents();
    for (Editor *openEditor : w.editors)
        openEditor->setModified(false);
}

static void testUiAndPerformance(MainWindow &w, FindReplaceDialog *dlg)
{
    printf("== Regression: UI-Sync und Performance ==\n");
    bool paletteFound = false, joinFound = false, duplicateActions = false;
    QSet<QAction *> uniqueActions;
    const QList<QAction *> actions = w.commandActions();
    for (QAction *action : actions) {
        if (action->shortcut() == QKeySequence(QStringLiteral("Ctrl+K")))
            paletteFound = true;
        if (action->text().contains(QStringLiteral("Zeilen verbinden")))
            joinFound = true;
        if (uniqueActions.contains(action))
            duplicateActions = true;
        else
            uniqueActions.insert(action);
    }
    CHECK(actions.size() > 100, "Befehlspalette erfasst die Menueaktionen");
    CHECK(paletteFound && joinFound, "Neue Aktionen sind in der Befehlspalette auffindbar");
    CHECK(!duplicateActions, "Menueaktionen erscheinen nicht doppelt in der Palette");

    Editor *a = newDoc(w, QStringLiteral("a"));
    Editor *b = newDoc(w, QStringLiteral("b"));
    a->setReadOnly(true);
    b->setReadOnly(false);
    w.tabs->setCurrentWidget(a);
    w.onTabChanged();
    CHECK(w.actReadOnly->isChecked(), "Read-only-Action folgt Tab A");
    w.tabs->setCurrentWidget(b);
    w.onTabChanged();
    CHECK(!w.actReadOnly->isChecked(), "Read-only-Action folgt Tab B");
    a->encoding = QStringLiteral("utf-16-le");
    w.tabs->setCurrentWidget(a);
    w.onTabChanged();
    bool encodingChecked = false;
    for (QAction *action : w.encodingActions) {
        if (action->isChecked()
            && action->property("encoding").toString() == QLatin1String("utf-16-le"))
            encodingChecked = true;
    }
    CHECK(encodingChecked, "Encoding-Action folgt dem aktiven Dokument");
    w.applyLexer(a, QStringLiteral("Python"));
    bool languageChecked = false;
    for (QAction *action : w.languageActions) {
        if (action->isChecked()
            && action->property("lang").toString() == QLatin1String("Python"))
            languageChecked = true;
    }
    CHECK(languageChecked, "Sprach-Action folgt dem aktiven Dokument");

    QString large;
    for (int i = 0; i < 5000; ++i)
        large += QStringLiteral("foo ä\n");
    Editor *ed = newDoc(w, large);
    QElapsedTimer timer;
    timer.start();
    const int count = w.countMatches(ed, QStringLiteral("foo"), false, false, false);
    const qint64 countMs = timer.elapsed();
    printf("info: 5000 Unicode-Treffer in %lld ms\n", static_cast<long long>(countMs));
    CHECK(count == 5000, "Grosse Unicode-Suche zaehlt exakt");
    CHECK(countMs < 5000, "Grosse Unicode-Suche bleibt unter 5 s");
    timer.start();
    for (int i = 0; i < 500; ++i) {
        ed->setCursorPosition(i % ed->lines(), 0);
        w.updateStatus();
    }
    const qint64 statusMs = timer.elapsed();
    printf("info: 500 Statusupdates in %lld ms\n", static_cast<long long>(statusMs));
    CHECK(statusMs < 5000, "Statusupdates lesen nicht mehr bei jeder Bewegung die ganze Datei");

    ed = newDoc(w, QString(1000, QLatin1Char('a')));
    timer.start();
    const int emptyCount = w.countMatches(ed, QStringLiteral("x*"), true, false, false);
    const qint64 emptyMs = timer.elapsed();
    printf("info: 1001 leere Treffer in %lld ms\n", static_cast<long long>(emptyMs));
    CHECK(emptyCount == 1001, "1000 Zeichen ergeben 1001 leere Regex-Treffer");
    CHECK(emptyMs < 5000, "1001 leere Treffer terminieren unter 5 s");

    ed = newDoc(w, QString(100, QLatin1Char('a')));
    resetDialog(dlg, QStringLiteral("x*"), QStringLiteral("-"), true);
    timer.start();
    dlg->replaceAll();
    const qint64 replaceMs = timer.elapsed();
    printf("info: 101 leere Ersetzungen in %lld ms\n", static_cast<long long>(replaceMs));
    CHECK(ed->text().size() == 201, "101 leere Ersetzungen erzeugen exakt 201 Zeichen");
    CHECK(replaceMs < 5000, "101 leere Ersetzungen terminieren unter 5 s");
}

static void testV170Regressions(MainWindow &w, FindReplaceDialog *dlg)
{
    printf("== Regression: v1.7.0 ==\n");
    CHECK(roleForStyleDescription(QStringLiteral("em")) == "decorator",
          "roleForStyleDescription erkennt exaktes 'em' als decorator");
    CHECK(roleForStyleDescription(QStringLiteral("member")) != "decorator",
          "roleForStyleDescription verwechselt 'member' nicht mit 'em'");
    CHECK(roleForStyleDescription(QStringLiteral("item")) != "decorator",
          "roleForStyleDescription verwechselt 'item' nicht mit 'em'");

    const npplx::LangDef *dpr = npplx::findByPath(QStringLiteral("unit.dpr"));
    const npplx::LangDef *dfm = npplx::findByPath(QStringLiteral("form.dfm"));
    const npplx::LangDef *pas = npplx::findByPath(QStringLiteral("prog.pas"));
    CHECK(dpr && dpr->name == QLatin1String("Delphi"), ".dpr wird als Delphi erkannt");
    CHECK(dfm && dfm->name == QLatin1String("Delphi"), ".dfm wird als Delphi erkannt");
    CHECK(pas && pas->name == QLatin1String("Pascal"), ".pas wird weiterhin als Pascal erkannt");

    const QString nulPath = QStringLiteral("/tmp/npplx_regression_nul.txt");
    QByteArray nulBytes("abc\0xyz", 7);
    CHECK(writeBytes(nulPath, nulBytes), "NUL-Byte-Testdatei angelegt");
    w.openFile(nulPath);
    Editor *nulEd = w.currentEditor();
    CHECK(nulEd && nulEd->filepath == nulPath, "NUL-Byte-Datei wird geoeffnet");
    CHECK(nulEd && nulEd->SendScintilla(QsciScintilla::SCI_GETLENGTH) == 7,
          "openFile bewahrt Laenge inkl. eingebettetem NUL-Byte");
    if (nulEd) nulEd->setModified(false);
    QFile::remove(nulPath);

    Editor *ed = newDoc(w, QStringLiteral("line1\nline2\nline3\n"));
    const bool prevLineno = w.flagLineno;
    w.flagLineno = false;
    w.updateLineNumberMargin(ed);
    w.zoom(1);
    CHECK(ed->marginWidth(0) == 0, "zoom() haelt ausgeblendete Zeilennummern verborgen");
    w.flagLineno = prevLineno;
    w.updateLineNumberMargin(ed);

    ed = newDoc(w, QStringLiteral("alpha\nbeta\ngamma\n"));
    CHECK(w.countMatches(ed, QStringLiteral("^beta$"), true, false, false) == 1,
          "Regex ^/$ matched mehrzeilig (MultilineOption)");
    ed->setSelection(1, 0, 1, 4);
    resetDialog(dlg, QStringLiteral("(?<=^)beta"), QStringLiteral("BETA"), true);
    dlg->replaceOne();
    CHECK(ed->text() == QStringLiteral("alpha\nBETA\ngamma\n"),
          "replaceOne prueft Regex-Lookbehind im Dokumentkontext");

    ed = newDoc(w, QStringLiteral("one\ntwo\n"));
    ed->setReadOnly(true);
    ed->setCursorPosition(0, 0);
    w.deleteLine();
    w.toggleLineComment();
    w.convertCase(0);
    CHECK(ed->text() == QStringLiteral("one\ntwo\n"),
          "Read-only-Dokument bleibt bei Zeilen-/Kommentar-/Case-Ops unveraendert");
    ed->setReadOnly(false);

    const QString mdHtml = markdownToHtml(QStringLiteral(
        "# Meine Überschrift\n\n> Zitat\n\n| A | B |\n|---|---|\n| 1 | 2 |\n"));
    CHECK(mdHtml.contains(QStringLiteral("<a name=")),
          "Markdown-Ueberschrift erzeugt Anker");
    CHECK(mdHtml.contains(QStringLiteral("<table")) && mdHtml.contains(QStringLiteral("Zitat")),
          "Markdown schliesst Blockquote und Tabelle sauber ab");
}

static void testV180Regressions(MainWindow &w)
{
    printf("== Regression: v1.8.0 ==\n");
    // 1) Batch REM Wortgrenzen-Guard: REMOVE darf nicht als Kommentar entfernt werden
    Editor *ed = newDoc(w, QStringLiteral("REMOVE foo\n"));
    w.applyLexer(ed, QStringLiteral("Batch"));
    ed->setCursorPosition(0, 0);
    w.toggleLineComment();
    CHECK(ed->text().startsWith(QStringLiteral("REM ")),
          "Batch REM kommentiert REMOVE statt es abzuschneiden");

    // 2) Developer/Text Tools: JSON pretty/minify, Base64, URL, Reverse, SortLen, Strip ANSI
    ed = newDoc(w, QStringLiteral("{\"a\":1,\"b\":2}"));
    w.applyTextTool(QStringLiteral("json_pretty"));
    CHECK(ed->text().contains(QLatin1Char('\n')), "JSON formatieren bricht um");
    w.applyTextTool(QStringLiteral("json_minify"));
    CHECK(ed->text() == QStringLiteral("{\"a\":1,\"b\":2}"), "JSON komprimieren entfernt Whitespace");

    ed = newDoc(w, QStringLiteral("hello"));
    w.applyTextTool(QStringLiteral("b64_enc"));
    CHECK(ed->text() == QStringLiteral("aGVsbG8="), "Base64 kodieren");
    w.applyTextTool(QStringLiteral("b64_dec"));
    CHECK(ed->text() == QStringLiteral("hello"), "Base64 dekodieren");

    ed = newDoc(w, QStringLiteral("a b/c"));
    w.applyTextTool(QStringLiteral("url_enc"));
    CHECK(ed->text().contains(QStringLiteral("%20")), "URL kodieren");
    w.applyTextTool(QStringLiteral("url_dec"));
    CHECK(ed->text() == QStringLiteral("a b/c"), "URL dekodieren");

    ed = newDoc(w, QStringLiteral("aaa\nb\ncc"));
    w.applyTextTool(QStringLiteral("reverse_lines"));
    CHECK(ed->text() == QStringLiteral("cc\nb\naaa"), "Zeilen umkehren");
    w.applyTextTool(QStringLiteral("sort_len"));
    CHECK(ed->text() == QStringLiteral("b\ncc\naaa"), "Nach Zeilenlaenge sortieren");

    ed = newDoc(w, QStringLiteral("\x1B[31mred\x1B[0m"));
    w.applyTextTool(QStringLiteral("strip_ansi"));
    CHECK(ed->text() == QStringLiteral("red"), "ANSI-Codes entfernen");

    // 3) Reopen Closed Tab
    const QString tmpPath = QStringLiteral("/tmp/npplx_v180_reopen.txt");
    CHECK(writeBytes(tmpPath, QByteArray("reopen_ok\n")), "Reopen-Testdatei angelegt");
    w.openFile(tmpPath);
    const int idx = w.tabs->currentIndex();
    CHECK(w.closeTab(idx), "Tab geschlossen");
    w.reopenClosedTab();
    CHECK(w.currentEditor() && w.currentEditor()->filepath == tmpPath,
          "Geschlossener Tab wird wiederhergestellt");
    QFile::remove(tmpPath);

    // 4) Funktionsliste erkennt Python-Symbole
    ed = newDoc(w, QStringLiteral("class Foo:\n    def bar(self):\n        pass\n"));
    w.applyLexer(ed, QStringLiteral("Python"));
    w.dockSymbols->setVisible(true);
    w.refreshSymbols();
    CHECK(w.symbolList->count() >= 2, "Funktionsliste extrahiert Python-Symbole");
    w.dockSymbols->setVisible(false);

    // 5) Markdown: Blockquote & Tabelle nebeneinander + Fenced Code mit fuehrender Leerzeile
    const QString md = markdownToHtml(QStringLiteral(
        "| A | B |\n|---|---|\n| 1 | 2 |\n> Zitat\n\n```\n\nline2\n~~~ \nline3\n```\n"));
    CHECK(md.indexOf(QStringLiteral("<table")) < md.indexOf(QStringLiteral("Zitat")),
          "Markdown bewahrt Reihenfolge von Tabelle und Blockquote");
    CHECK(md.contains(QStringLiteral("line3")),
          "Markdown-Codeblock schliesst nicht durch abweichenden Fence");

    // 6) readTextFileBest lehnt Verzeichnisse ab
    QString err;
    (void)readTextFileBest(QStringLiteral("/tmp"), &err);
    CHECK(!err.isEmpty(), "readTextFileBest lehnt Verzeichnis ab");
}

static void testV190Regressions(MainWindow &w)
{
    printf("== Regression: v1.9.0 ==\n");
    // 1) Unbound colliding QScintilla commands
    {
        Editor *ed = newDoc(w, QStringLiteral("alpha\nbeta\ngamma\n"));
        QsciCommandSet *cmds = ed->standardCommands();
        CHECK(cmds && cmds->find(QsciCommand::LineDelete)->key() == 0,
              "v1.9.0: QScintilla LineDelete (Ctrl+Shift+L) ist entbunden");
        CHECK(cmds && cmds->find(QsciCommand::LineCopy)->key() == 0,
              "v1.9.0: QScintilla LineCopy (Ctrl+Shift+T) ist entbunden");
        CHECK(cmds && cmds->find(QsciCommand::WordPartLeft)->key() == 0,
              "v1.9.0: QScintilla WordPartLeft (Ctrl+/) ist entbunden");
    }
    // 2) Multi-cursor selectNextOccurrence does NOT create duplicate selections on wrap
    {
        Editor *ed = newDoc(w, QStringLiteral("foo bar foo\n"));
        ed->setSelection(0, 0, 0, 3);
        w.selectNextOccurrence();
        CHECK(ed->SendScintilla(QsciScintillaBase::SCI_GETSELECTIONS) == 2,
              "v1.9.0: Alt+D markiert zweites Vorkommen");
        w.selectNextOccurrence();
        CHECK(ed->SendScintilla(QsciScintillaBase::SCI_GETSELECTIONS) == 2,
              "v1.9.0: Alt+D erzeugt keine doppelten Selektionen beim Wrap");
    }
    // 3) Invalid Base64 does not corrupt buffer
    {
        Editor *ed = newDoc(w, QStringLiteral("!!!not-base64!!!"));
        w.applyTextTool(QStringLiteral("b64_dec"));
        CHECK(ed->text() == QStringLiteral("!!!not-base64!!!"),
              "v1.9.0: Ungültiges Base64 überschreibt Buffer nicht");
    }
    // 4) CRLF-safe reverse_lines
    {
        Editor *ed = newDoc(w, QStringLiteral("eins\r\nzwei\r\ndrei\r\n"));
        ed->detectEol(ed->text());
        w.applyTextTool(QStringLiteral("reverse_lines"));
        CHECK(ed->text() == QStringLiteral("drei\r\nzwei\r\neins\r\n"),
              "v1.9.0: reverse_lines erhält CRLF und schließendes Zeilenende");
    }
    // 5) Bookmark Power Suite (invert + delete unmarked)
    {
        Editor *ed = newDoc(w, QStringLiteral("a\nb\nc\n"));
        w.toggleBookmarkAt(ed, 1);
        w.bookmarkLinesOp(QStringLiteral("invert"));
        CHECK((ed->markersAtLine(0) & (1u << ed->bmMarker)) != 0
                  && (ed->markersAtLine(1) & (1u << ed->bmMarker)) == 0,
              "v1.9.0: Lesezeichen umkehren");
        w.bookmarkLinesOp(QStringLiteral("del_unmarked"));
        CHECK(ed->text().contains(QLatin1Char('a')) && !ed->text().contains(QLatin1Char('b')),
              "v1.9.0: Nicht markierte Zeilen löschen");
    }
    // 6) 5-Color Style Token Highlighting
    {
        Editor *ed = newDoc(w, QStringLiteral("tok x tok y\n"));
        ed->setSelection(0, 0, 0, 3);
        w.applyStyleToken(0);
        const long ind = ed->SendScintilla(QsciScintillaBase::SCI_INDICATORVALUEAT, 9UL, 0L);
        CHECK(ind != 0, "v1.9.0: Token-Hervorhebung Stil 1 gesetzt");
        w.clearStyleTokens();
        const long indAfter = ed->SendScintilla(QsciScintillaBase::SCI_INDICATORVALUEAT, 9UL, 0L);
        CHECK(indAfter == 0, "v1.9.0: Token-Hervorhebungen entfernt");
    }
    // 7) Split View shared buffer + clean release
    {
        Editor *ed = newDoc(w, QStringLiteral("shared doc\n"));
        w.toggleSplitView(true);
        CHECK(w.splitEditor && w.splitEditor->isVisible() && w.splitDocPtr != nullptr,
              "v1.9.0: Geteilte Ansicht öffnet mit gemeinsamem Puffer");
        CHECK(w.splitEditor->text() == ed->text(),
              "v1.9.0: Geteilte Ansicht zeigt identischen Inhalt");
        w.toggleSplitView(false);
        CHECK(!w.splitEditor && w.splitDocPtr == nullptr,
              "v1.9.0: Geteilte Ansicht gibt Dokumentreferenz sauber frei");
    }
    // 8) Document Map dock exists
    CHECK(w.dockMap != nullptr && w.mapWidget != nullptr,
          "v1.9.0: Dokumentenübersicht-Dock ist vorhanden");
}

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("NppLX-regression-test"));
    QApplication::setOrganizationName(QStringLiteral("NppLX-regression-test"));
    QTemporaryDir settingsDir;
    if (!settingsDir.isValid())
        return 2;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir.path());
    QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, settingsDir.path());

    MainWindow w;
    w.show();
    QCoreApplication::processEvents();
    w.showFindDialog();
    FindReplaceDialog *dlg = w.findDialog;
    dlg->hide();

    testLineOperations(w);
    testSearch(w, dlg);
    testEncodingAndSaving(w);
    testMarkdown();
    testFindInFiles(w);
    testRunnerSecurity(w);
    testUiAndPerformance(w, dlg);
    testV170Regressions(w, dlg);
    testV180Regressions(w);
    testV190Regressions(w);

    for (Editor *ed : w.editors)
        ed->setModified(false);
    w.findTimer->stop();
    w.findState.reset();
    const qint64 shutdownPid = w.runStopPid;
    w.actRunStop->trigger();
    const bool shutdownStopped = waitFor([&] {
        return !w.runStopRequested
               && (!w.runProc || w.runProc->state() == QProcess::NotRunning)
               && w.runStopPid == 0;
    }, 4000);
    CHECK(shutdownStopped && processGoneOrZombie(shutdownPid),
          "Regression-Shutdown hinterlaesst keinen laufenden OS-Prozess");
    w.closeAll();
    QCoreApplication::processEvents();
    printf("\n==== REGRESSION: %d Checks, %d Fehler ====\n", checks, failures);
    return failures ? 1 : 0;
}
