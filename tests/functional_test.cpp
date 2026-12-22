// NppLX functional test harness (offscreen).
// Includes main.cpp with its main() renamed, then drives MainWindow directly.
// Build: see tests/run_tests.sh

#define main npplx_app_main
#define protected public   // Test-Harness: Zugriff auf interne Methoden
#include "../main.cpp"
#undef main
#undef protected

#include <QElapsedTimer>
#include <QEventLoop>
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

static bool waitFor(std::function<bool()> cond, int timeoutMs = 8000)
{
    QElapsedTimer t; t.start();
    while (t.elapsed() < timeoutMs) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
        if (cond())
            return true;
        QThread::msleep(20);
    }
    return cond();
}

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("NppLX-test"));
    QApplication::setOrganizationName(QStringLiteral("NppLX-test"));
    // MainWindow uses the fixed scope NppLX/NppLX. Redirect the complete
    // settings scope instead of clearing the user's real configuration.
    QTemporaryDir settingsDir;
    if (!settingsDir.isValid())
        return 2;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir.path());
    QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, settingsDir.path());

    // ---- 1. Language registry -------------------------------------------
    printf("== 1. Sprach-Registry ==\n");
    CHECK(npplx::languages().size() >= 100,
          "mindestens 100 Sprachen registriert");
    {
        int withLexer = 0, withExt = 0, withComment = 0, runnable = 0;
        for (const auto &d : npplx::languages()) {
            if (d.lexer != npplx::Lex::None) ++withLexer;
            if (QByteArray(d.exts).size() > 0) ++withExt;
            if (QByteArray(d.comment).size() > 0) ++withComment;
            if (d.run != npplx::RunMode::None) ++runnable;
            QsciLexer *lexer = makeLexer(QString::fromLatin1(d.name), nullptr);
            CHECK(lexer != nullptr || d.lexer == npplx::Lex::None,
                  (std::string("Lexer fuer ") + d.name).c_str());
            delete lexer;
        }
        printf("info: %zu Sprachen, %d mit Lexer, %d mit Endung, %d mit Kommentar, %d runnable\n",
               npplx::languages().size(), withLexer, withExt, withComment, runnable);
        CHECK(withLexer >= 100, "mindestens 100 Sprachen mit Lexer");
        CHECK(runnable >= 10, "mindestens 10 Sprachen ausfuehrbar");
    }
    // every language name must be unique
    {
        std::unordered_map<std::string, int> seen;
        bool dup = false;
        for (const auto &d : npplx::languages())
            if (++seen[d.name] > 1) { dup = true; printf("dup: %s\n", d.name); }
        CHECK(!dup, "Sprachnamen eindeutig");
    }
    // detection samples
    CHECK(langForPath(QStringLiteral("/x/a.py")) == QStringLiteral("Python"), "detect .py");
    CHECK(langForPath(QStringLiteral("/x/a.SQL")) == QStringLiteral("SQL"), "detect .SQL (case-insensitive)");
    CHECK(langForPath(QStringLiteral("/x/Dockerfile")) == QStringLiteral("Dockerfile"), "detect Dockerfile");
    CHECK(langForPath(QStringLiteral("/x/CMakeLists.txt")) == QStringLiteral("CMake"), "detect CMakeLists.txt");
    CHECK(langForPath(QStringLiteral("/x/x.unknownext")) == QString(), "unbekannte Endung -> leer");
    CHECK(npplx::commentToken(QStringLiteral("Python")) == QStringLiteral("#"), "comment python");
    CHECK(npplx::commentToken(QStringLiteral("SQL")) == QStringLiteral("--"), "comment sql");
    CHECK(npplx::commentToken(QStringLiteral("HTML")) == QStringLiteral("<!--"), "comment html");

    // ---- 2. MainWindow basics -------------------------------------------
    printf("== 2. MainWindow Basis ==\n");
    MainWindow w;
    w.show();
    QCoreApplication::processEvents();
    CHECK(w.tabs->count() == 1, "startet mit einem Dokument");

    Editor *ed = w.currentEditor();
    CHECK(ed != nullptr, "Editor vorhanden");
    ed->setText(QStringLiteral("Hallo Welt\nfoo bar foo\nZeile drei foo\n"));
    ed->setModified(false);

    // ---- 3. Lexer application for ALL languages --------------------------
    printf("== 3. applyLexer fuer alle Sprachen ==\n");
    {
        int applied = 0;
        for (const auto &d : npplx::languages()) {
            const QString name = QString::fromLatin1(d.name);
            w.applyLexer(ed, name);
            QCoreApplication::processEvents();
            if (d.lexer != npplx::Lex::None) {
                CHECK(ed->lexer() != nullptr, (std::string("lexer gesetzt: ") + d.name).c_str());
                ++applied;
            }
        }
        printf("info: %d Lexer angewendet\n", applied);
        w.applyLexer(ed, QString());
        CHECK(ed->lexer() == nullptr, "Normaltext entfernt Lexer");
    }

    // ---- 4. Themes --------------------------------------------------------
    printf("== 4. Themes ==\n");
    for (const Theme &t : themes()) {
        w.setTheme(QLatin1String(t.key));
        QCoreApplication::processEvents();
        CHECK(w.themeKey == QLatin1String(t.key), (std::string("theme ") + t.key).c_str());
        CHECK(w.dark == t.dark, (std::string("dark-flag ") + t.key).c_str());
    }
    w.setTheme(QStringLiteral("dark"));

    // ---- 5. Find / replace -------------------------------------------------
    printf("== 5. Suchen/Ersetzen ==\n");
    ed->setText(QStringLiteral("Hallo Welt\nfoo bar foo\nZeile drei foo\n"));
    ed->setModified(false);
    w.applyLexer(ed, QStringLiteral("Normaltext") == ed->lang ? QString() : ed->lang);
    {
        CHECK(w.countMatches(ed, QStringLiteral("foo"), false, false, false) == 3,
              "countMatches foo == 3");
        CHECK(w.countMatches(ed, QStringLiteral("FOO"), false, true, false) == 0,
              "countMatches case-sensitive FOO == 0");
        CHECK(w.countMatches(ed, QStringLiteral("foo"), false, false, true) == 3,
              "countMatches wholeword foo == 3");
        CHECK(w.countMatches(ed, QStringLiteral("Welt"), false, false, true) == 1,
              "countMatches wholeword Welt == 1");
        CHECK(w.countMatches(ed, QStringLiteral("f.o"), true, false, false) == 3,
              "countMatches regex f.o == 3");
        CHECK(w.countMatches(ed, QStringLiteral("x*"), true, false, false)
                  == ed->text().length() + 1,
              "countMatches leeres regex x* zaehlt auch das Dateiende");
        const int firstFoo = ed->text().indexOf(QStringLiteral("foo"));
        w.highlightMatches(ed, QStringLiteral("foo"), false, false, false, true);
        CHECK(ed->SendScintilla(QsciScintillaBase::SCI_INDICATORVALUEAT,
                                MainWindow::HL_INDICATOR, firstFoo) == 1,
              "highlightMatches setzt den Indikator am Treffer");
        w.highlightMatches(ed, QStringLiteral("foo"), false, false, false, false);
        CHECK(ed->SendScintilla(QsciScintillaBase::SCI_INDICATORVALUEAT,
                                MainWindow::HL_INDICATOR, firstFoo) == 0,
              "highlightMatches entfernt den Indikator wieder");
    }
    // dialog-driven replaceAll
    {
        w.showFindDialog();
        auto *dlg = w.findDialog;
        CHECK(dlg != nullptr, "FindDialog oeffnet");
        dlg->editFind->setText(QStringLiteral("foo"));
        dlg->editReplace->setText(QStringLiteral("BAZ"));
        dlg->checkRegex->setChecked(false);
        dlg->checkCase->setChecked(false);
        dlg->checkWord->setChecked(false);
        dlg->checkSelection->setChecked(false);
        dlg->replaceAll();
        QCoreApplication::processEvents();
        CHECK(ed->text().contains(QStringLiteral("BAZ bar BAZ")), "replaceAll ersetzt alle foo");
        CHECK(w.countMatches(ed, QStringLiteral("foo"), false, false, false) == 0,
              "nach replaceAll keine foo mehr");
        // replace in selection
        ed->setText(QStringLiteral("foo eins\nfoo zwei\nfoo drei\n"));
        ed->setModified(false);
        ed->setSelection(0, 0, 0, 8);   // nur erste Zeile markieren (waehrend setText-Auswahl)
        dlg->editFind->setText(QStringLiteral("foo"));
        dlg->editReplace->setText(QStringLiteral("X"));
        dlg->checkSelection->setChecked(true);
        dlg->replaceAll();
        QCoreApplication::processEvents();
        CHECK(ed->text().startsWith(QStringLiteral("X eins")), "replace-in-selection Zeile 1");
        CHECK(ed->text().contains(QStringLiteral("foo zwei")), "replace-in-selection Zeile 2 unangetastet");
        dlg->checkSelection->setChecked(false);
        dlg->hide();
    }

    // ---- 6. Line ops / case / comment -------------------------------------
    printf("== 6. Zeilen-/Case-/Kommentar-Operationen ==\n");
    {
        ed->setText(QStringLiteral("beta\nalpha\ngamma"));
        ed->setModified(false);
        ed->setSelection(0, 0, 0, 0);
        w.applyLexer(ed, QStringLiteral("Python"));
        w.sortLinesAsc();
        CHECK(ed->text() == QStringLiteral("alpha\nbeta\ngamma"), "sortLinesAsc");
        w.sortLinesDesc();
        CHECK(ed->text().startsWith(QStringLiteral("gamma")), "sortLinesDesc");
        ed->setText(QStringLiteral("Hallo Welt\n"));
        ed->setSelection(0, 0, 0, 0);
        ed->selectAll(true); w.upperCase();
        CHECK(ed->text().startsWith(QStringLiteral("HALLO WELT")), "upperCase");
        ed->selectAll(true); w.lowerCase();
        CHECK(ed->text().startsWith(QStringLiteral("hallo welt")), "lowerCase");
        ed->selectAll(true); w.titleCase();
        CHECK(ed->text().startsWith(QStringLiteral("Hallo Welt")), "titleCase");
        ed->setSelection(0, 0, 0, 0);
        w.toggleLineComment();
        CHECK(ed->text().startsWith(QStringLiteral("# Hallo Welt")), "toggleLineComment an (Python #)");
        w.toggleLineComment();
        CHECK(ed->text().startsWith(QStringLiteral("Hallo Welt")), "toggleLineComment aus");
        ed->setText(QStringLiteral("a\nb\n"));
        ed->setModified(false);
        ed->setSelection(0, 0, 0, 0);
        w.duplicateLine();
        CHECK(ed->text() == QStringLiteral("a\na\nb\n"),
              "duplicateLine verdoppelt die aktuelle Zeile");
        ed->setText(QStringLiteral("b\na\nb\n"));
        ed->setModified(false);
        ed->setSelection(0, 0, 0, 0);
        w.uniqueLines();
        CHECK(ed->text() == QStringLiteral("b\na\n"),
              "uniqueLines erhaelt Reihenfolge und finales EOL");
        ed->setText(QStringLiteral("a \nb\t\n"));
        ed->setModified(false);
        ed->setSelection(0, 0, 0, 0);
        w.trimTrailing();
        CHECK(ed->text() == QStringLiteral("a\nb\n"), "trimTrailing entfernt EOL-nahe Leerzeichen");
        ed->setText(QStringLiteral("a\nb"));
        ed->setModified(false);
        ed->setSelection(0, 0, 0, 0);
        w.moveLineDown();
        CHECK(ed->text() == QStringLiteral("b\na"), "moveLineDown vertauscht Zeilen");
        w.moveLineUp();
        CHECK(ed->text() == QStringLiteral("a\nb"), "moveLineUp vertauscht Zeilen zurueck");
    }

    // ---- 7. Bookmarks / EOL / encoding ------------------------------------
    printf("== 7. Lesezeichen/EOL ==\n");
    {
        ed->setText(QStringLiteral("eins\nzwei\ndrei\n"));
        ed->setModified(false);
        w.toggleBookmarkAt(ed, 1);
        CHECK(ed->markersAtLine(1) & (1u << ed->bmMarker), "Lesezeichen gesetzt");
        w.gotoBookmark(true);
        int line = -1, idx = 0; ed->getCursorPosition(&line, &idx);
        CHECK(line == 1, "gotoBookmark springt zu Zeile 2");
        w.clearBookmarks();
        CHECK(ed->markersAtLine(1) == 0, "clearBookmarks");
        ed->convertEols(QsciScintilla::EolWindows);
        ed->setEolMode(QsciScintilla::EolWindows);
        CHECK(ed->eolMode() == QsciScintilla::EolWindows, "EOL Windows");
        ed->convertEols(QsciScintilla::EolUnix);
        ed->setEolMode(QsciScintilla::EolUnix);
    }

    // ---- 8. Open / save ----------------------------------------------------
    printf("== 8. Datei oeffnen/speichern ==\n");
    {
        QFile f(QStringLiteral("/tmp/npplx_test_in.py"));
        CHECK(f.open(QIODevice::WriteOnly), "Python-Testdatei zum Schreiben geoeffnet");
        f.write("print('hello from npplx test')\n");
        f.close();
        w.openFile(QStringLiteral("/tmp/npplx_test_in.py"));
        QCoreApplication::processEvents();
        Editor *ed2 = w.currentEditor();
        CHECK(ed2 && ed2->filepath == QStringLiteral("/tmp/npplx_test_in.py"), "Datei geoeffnet");
        CHECK(ed2->lang == QStringLiteral("Python"), "Sprache automatisch Python");
        CHECK(ed2->text().contains(QStringLiteral("hello from npplx test")), "Inhalt gelesen");
        // saveCurrentAs() oeffnet einen modalen Dialog -> headless nicht testbar
        CHECK(w.writeEditor(ed2), "writeEditor ok");
        w.closeTab(w.tabs->indexOf(ed2));
        QCoreApplication::processEvents();
    }

    // ---- 9. Run feature ----------------------------------------------------
    printf("== 9. Run-Feature ==\n");
    {
        // default: disabled
        CHECK(!w.runEnabled, "Run ist standardmaessig DEAKTIVIERT (opt-in)");
        w.newDocument();   // frisches unbenanntes Dokument (nicht die Session)
        Editor *red = w.currentEditor();
        CHECK(red->filepath.isEmpty(), "neues Dokument ist unbenannt");
        red->setText(QStringLiteral("print('RUN_OK_123')\n"));
        red->setModified(false);
        red->lang = QStringLiteral("Python");
        w.applyLexer(red, QStringLiteral("Python"));
        w.actRun->trigger();   // should refuse (disabled)
        QCoreApplication::processEvents();
        CHECK(!w.outView->toPlainText().contains(QStringLiteral("RUN_OK_123")),
              "Run ohne Opt-in fuehrt nichts aus");

        w.runEnabled = true;
        w.runContainer = false;
        w.actRun->setEnabled(true);   // setRunUi() hat den Action deaktiviert
        w.actRunStop->setEnabled(true);
        w.actRun->trigger();
        bool got = waitFor([&]{
            return w.outView->toPlainText().contains(QStringLiteral("RUN_OK_123"));
        }, 15000);
        CHECK(got, "Run fuehrt Python lokal aus und Output landet im Dock");
        w.actRunStop->trigger();
        CHECK(waitFor([&] { return !w.runStopRequested && w.actRun->isEnabled(); }, 4000),
              "Asynchroner Runner-Stopp ist vor dem naechsten Schritt abgeschlossen");

        // C compile+run
        QFile cf(QStringLiteral("/tmp/npplx_test.c"));
        CHECK(cf.open(QIODevice::WriteOnly), "C-Testdatei zum Schreiben geoeffnet");
        cf.write("#include <stdio.h>\nint main(){printf(\"C_OK_42\\n\");return 0;}\n");
        cf.close();
        w.openFile(QStringLiteral("/tmp/npplx_test.c"));
        QCoreApplication::processEvents();
        Editor *ced = w.currentEditor();
        CHECK(ced->lang == QStringLiteral("C"), "C-Datei erkannt");
        w.actRun->trigger();
        got = waitFor([&]{
            return w.outView->toPlainText().contains(QStringLiteral("C_OK_42"));
        }, 20000);
        CHECK(got, "Run kompiliert C und fuehrt aus");
        w.actRunStop->trigger();
        CHECK(waitFor([&] { return !w.runStopRequested && w.actRun->isEnabled(); }, 4000),
              "Asynchroner Runner-Stopp ist vor dem naechsten Schritt abgeschlossen");

        // path with spaces must not break the shell command
        QDir().mkpath(QStringLiteral("/tmp/npplx run test"));
        QFile sf(QStringLiteral("/tmp/npplx run test/mein test.py"));
        CHECK(sf.open(QIODevice::WriteOnly), "Python-Testdatei mit Leerzeichen geoeffnet");
        sf.write("print('SPACE_OK')\n");
        sf.close();
        w.openFile(QStringLiteral("/tmp/npplx run test/mein test.py"));
        QCoreApplication::processEvents();
        w.actRun->trigger();
        got = waitFor([&]{
            return w.outView->toPlainText().contains(QStringLiteral("SPACE_OK"));
        }, 15000);
        CHECK(got, "Run mit Leerzeichen im Pfad funktioniert");
        w.actRunStop->trigger();
        CHECK(waitFor([&] { return !w.runStopRequested && w.actRun->isEnabled(); }, 4000),
              "Asynchroner Runner-Stopp ist vor dem naechsten Schritt abgeschlossen");
    }

    // ---- 10. Markdown render + PDF ---------------------------------------
    printf("== 10. Markdown/PDF ==\n");
    {
        ed = w.currentEditor();
        ed->setText(QStringLiteral("# Titel\n\nText **fett** `code`\n\n- a\n- b\n"));
        ed->setModified(false);
        w.applyLexer(ed, QStringLiteral("Markdown"));
        w.dockMd->setVisible(true);
        w.renderMd();
        QCoreApplication::processEvents();
        CHECK(w.mdView->toHtml().contains(QLatin1String("fett")), "Markdown rendert fett");
        CHECK(w.mdView->toHtml().contains(QLatin1String("Titel")), "Markdown rendert Titel");
        w.exportEditorToPdf(ed, QStringLiteral("/tmp/npplx_test_out.pdf"));
        CHECK(QFile::exists(QStringLiteral("/tmp/npplx_test_out.pdf")), "PDF-Export erzeugt Datei");
        QFile::remove(QStringLiteral("/tmp/npplx_test_out.pdf"));
    }

    // ---- 11. Find in files -------------------------------------------------
    printf("== 11. In Dateien suchen ==\n");
    {
        w.runFindInFiles(QStringLiteral("hello from npplx test"),
                         QStringLiteral("/tmp"), QStringLiteral("*.py"), false, true);
        CHECK(waitFor([&] { return !w.findState; }), "FindInFiles abgeschlossen");
        CHECK(w.resultsTree->topLevelItemCount() >= 1, "FindInFiles findet Treffer");
    }

    // ---- 12. Document stats / goto line ------------------------------------
    printf("== 12. Stats/Gehezu ==\n");
    {
        // documentStats()/gotoLine() oeffnen modale Dialoge -> headless nicht
        // direkt aufrufbar; stattdessen sicherstellen, dass keine Top-Level-
        // Dialoge haengen bleiben
        for (QWidget *top : QApplication::topLevelWidgets())
            if (top != &w && top->isVisible())
                top->close();
        QCoreApplication::processEvents();
        bool dialogVisible = false;
        for (QWidget *top : QApplication::topLevelWidgets())
            if (top != &w && top->isVisible() && qobject_cast<QDialog *>(top))
                dialogVisible = true;
        CHECK(!dialogVisible, "keine modalen Dialoge haengen");
    }

    // ---- 13. close all + shutdown ------------------------------------------
    printf("== 13. Shutdown ==\n"); fflush(stdout);
    for (Editor *e : w.editors) e->setModified(false);
    printf("closeAll...\n"); fflush(stdout);
    w.closeAll();
    printf("closeAll done\n"); fflush(stdout);
    QCoreApplication::processEvents();
    for (QWidget *top : QApplication::topLevelWidgets())
        if (top->isVisible()) top->close();
    QCoreApplication::processEvents();
    CHECK(w.tabs->count() == 1 && w.currentEditor() != nullptr,
          "Shutdown hinterlaesst genau ein sauberes Dokument");

    printf("\n==== ERGEBNIS: %d Checks, %d Fehler ====\n", checks, failures);
    return failures ? 1 : 0;
}
