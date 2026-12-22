// Search, Unicode and live-performance regression tests (offscreen).
#define main npplx_app_main
#define protected public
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

using ByteRange = QPair<long, long>;

static bool waitFor(const std::function<bool()> &condition, int timeoutMs = 3000)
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

static Editor *newDoc(MainWindow &window, const QString &text)
{
    window.newDocument();
    Editor *editor = window.currentEditor();
    editor->setText(text);
    editor->setModified(false);
    editor->setSelection(0, 0, 0, 0);
    return editor;
}

static void testLiteralBudget(MainWindow &window)
{
    printf("== Search: Literal-Budget und Live-Debounce ==\n");
    Editor *editor = newDoc(window, QString(2 * 1024 * 1024, QLatin1Char('a')));
    QElapsedTimer timer;
    timer.start();
    const int count = window.countMatches(editor, QStringLiteral("a"), false, false, false);
    const qint64 elapsed = timer.elapsed();
    printf("info: Literal-Suche auf 2 MiB: %d Treffer in %lld ms\n",
           count, static_cast<long long>(elapsed));
    CHECK(elapsed < 1500, "Literal-Suche hat ein wirksames Zeitbudget");
    CHECK(count <= RegexResultLimit, "Literal-Suche respektiert das Ergebnislimit");
    CHECK(window.lastSearchResult == RegexRunResult::TimeLimit
              || window.lastSearchResult == RegexRunResult::LimitReached,
          "Unvollstaendige Literal-Suche wird als Limit gemeldet");

    editor = newDoc(window, QStringLiteral("aaaa"));
    int seen = 0;
    const RegexRunResult limited = window.forEachMatch(
        editor, QStringLiteral("a"), false, false, false,
        [&seen](long, long) { ++seen; }, 1000, 2);
    CHECK(seen == 2 && limited == RegexRunResult::LimitReached,
          "Literal-Ergebnislimit stoppt exakt nach zwei Treffern");

    editor = newDoc(window, QString(2 * 1024 * 1024, QLatin1Char('a')));
    timer.restart();
    QCoreApplication::processEvents();
    const qint64 initialPaintMs = timer.elapsed();
    printf("info: initialer Paint der 2-MiB-Einzeilen-Datei: %lld ms\n",
           static_cast<long long>(initialPaintMs));
    CHECK(initialPaintMs < 1000, "Initialer Paint bleibt unter 1s");
    window.showFindDialog();
    FindReplaceDialog *dialog = window.findDialog;
    dialog->checkRegex->setChecked(false);
    dialog->checkHighlight->setChecked(true);
    dialog->editFind->clear();
    dialog->updateCount();
    dialog->editFind->setText(QStringLiteral("a"));
    timer.restart();
    dialog->updateCount();
    const qint64 directMs = timer.elapsed();
    printf("info: direkter Live-Refresh: %lld ms, Label=%s\n",
           static_cast<long long>(directMs),
           dialog->labelCount->text().toUtf8().constData());
    CHECK(directMs < 1000, "Explizites Zaehlen bleibt unter 1s");
    CHECK(dialog->labelCount->text()
              == I18n::t(QStringLiteral("%1 Treffer")).arg(RegexResultLimit),
          "Explizites Zaehlen nutzt das grosse Ergebnisbudget");
    dialog->editFind->clear();
    dialog->updateCount();
    timer.restart();
    QCoreApplication::processEvents();
    const qint64 drainMs = timer.elapsed();
    printf("info: Paint-Drain vor Debounce: %lld ms\n",
           static_cast<long long>(drainMs));
    CHECK(drainMs < 1000, "Große Dokumente loesen keinen Indicator-Paint aus");
    timer.restart();
    dialog->editFind->setText(QStringLiteral("a"));
    const qint64 inputMs = timer.elapsed();
    CHECK(inputMs < 100, "Texteingabe startet keine synchrone Ganzdokumentsuche");
    CHECK(dialog->labelCount->text() == I18n::t(QStringLiteral("0 Treffer")),
          "Live-Suche ist vor dem Debounce noch unveraendert");
    const bool updated = waitFor([&] {
        return dialog->labelCount->text() != I18n::t(QStringLiteral("0 Treffer"));
    }, 1500);
    printf("info: debouncede Live-Suche gesamt %lld ms\n",
           static_cast<long long>(timer.elapsed()));
    CHECK(updated && timer.elapsed() < 500,
          "Debouncte Live-Suche bleibt unter 500 ms");
    CHECK(dialog->labelCount->text().contains(QStringLiteral("1 MiB")),
          "Live-Suche ueber 1 MiB wird vor der Dokumentkopie uebersprungen");
    dialog->hide();
}

static void testRegexVerbs(MainWindow &window)
{
    printf("== Search: PCRE2-Limit-Verben ==\n");
    for (const QString &verb : {QStringLiteral("(*LIMIT_MATCH=999999999)"),
                                QStringLiteral("(*LIMIT_DEPTH=999999999)"),
                                QStringLiteral("(*LIMIT_HEAP=999999999)"),
                                QStringLiteral("(*LIMIT_RECURSION=999999999)")}) {
        CHECK(hasUserRegexLimitVerb(verb), "Nutzer-Limit-Verb wird erkannt");
    }
    const QString escaped = QStringLiteral("\\(\\*LIMIT_MATCH=999999999\\)");
    CHECK(!hasUserRegexLimitVerb(escaped),
          "Escaped Literal ist kein Limit-Verb");
    CHECK(buildSearchPattern(escaped, true, true, false).isValid(),
          "Escaped Literal bleibt ein valides Suchmuster");

    const QString customPattern = QStringLiteral("(*LIMIT_MATCH=999999999)abc");
    const QRegularExpression customRegex = buildSearchPattern(
        customPattern, false, true, false);
    Editor *customEditor = newDoc(window, QStringLiteral("abc"));
    const int customCount = window.countMatches(
        customEditor, customPattern, true, false, false);
    CHECK(customRegex.pattern().contains(QStringLiteral("(*LIMIT_MATCH=50000)"))
              && customCount == 1 && window.lastSearchResult == RegexRunResult::Completed,
          "App-Limit bleibt bei Nutzer-Verben aktiv und normale Suche funktioniert");

    Editor *editor = newDoc(window, QString(28, QLatin1Char('a')) + QLatin1Char('b'));
    QElapsedTimer timer;
    timer.start();
    const int count = window.countMatches(
        editor, QStringLiteral("(*LIMIT_MATCH=999999999)^(a+)+$"), true, false, false);
    printf("info: Verb-Suche count=%d result=%d ms=%lld valid=%d\n", count,
           static_cast<int>(window.lastSearchResult),
           static_cast<long long>(timer.elapsed()),
           buildSearchPattern(QStringLiteral("(*LIMIT_MATCH=999999999)^(a+)+$"),
                              true, true, false).isValid());
    CHECK(timer.elapsed() < 1000 && count == 0
              && window.lastSearchResult == RegexRunResult::LimitReached,
          "Nutzer-Limit-Verb kann das App-Limit nicht erhoehen");
}

static void testPreviewAndReplacement()
{
    printf("== Search: Preview-Speicher und Ersatzgruppen ==\n");
    const QString longLine(10000, QLatin1Char('x'));
    const QString preview = searchPreviewText(longLine, 0, longLine.size(), 5000, 10);
    CHECK(preview.size() <= SearchPreviewMax + 6,
          "Treffer-Vorschau ist auf Kontext plus Ellipsen begrenzt");
    CHECK(preview.startsWith(QStringLiteral("..."))
              && preview.endsWith(QStringLiteral("...")),
          "Gekuerzte Vorschau kennzeichnet beide Richtungen");
    const QString longMatch = searchPreviewText(
        longLine, 0, longLine.size(), 0, longLine.size());
    CHECK(longMatch.size() <= SearchPreviewMax + 3,
          "Auch ein Treffer ueber die ganze Zeile wird begrenzt");

    const QRegularExpression regex(QStringLiteral("(a)(b)(c)(d)(e)"));
    const QRegularExpressionMatch match = regex.match(QStringLiteral("abcde"));
    CHECK(match.hasMatch(), "Fuenf Gruppen fuer Ersetzungstest vorhanden");
    CHECK(expandRegexReplacement(match, QStringLiteral("\\5")) == QStringLiteral("e"),
          "ASCII-Gruppenreferenz funktioniert weiter");
    const QString unicodeDigit = QStringLiteral("\\\u0665");
    CHECK(expandRegexReplacement(match, unicodeDigit) == unicodeDigit,
          "Unicode-Ziffer wird nicht als Gruppennummer interpretiert");
}

static void testCodepoints(MainWindow &window)
{
    printf("== Search: Codepoint- und Byte-Mapping ==\n");
    const QString text = QString::fromUtf8("A\xF0\x9F\x98\x80" "B");
    CHECK(codepointLength(text) == 3 && text.size() == 4,
          "Codepoint-Laenge unterscheidet sich von UTF-16-Einheiten");
    CHECK(utf16PositionForCodepoint(text, 2) == 3
              && codepointDistance(text, 0, 3) == 2,
          "Codepoint-zu-UTF-16-Rundreise ist konsistent");
    CHECK(previousUtf16Position(text, 3) == 1 && nextUtf16Position(text, 1) == 3,
          "Surrogate-Paar wird in beide Richtungen als ein Codepoint gelesen");
    const int expected[] = {0, 1, 1, 1, 1, 3, 4};
    for (int byte = 0; byte <= 6; ++byte)
        CHECK(utf16PositionForByte(text, byte) == expected[byte],
              "Byte-zu-UTF-16-Mapping inklusive Paarmitte");
    Utf16ByteMapper mapper(text);
    CHECK(mapper.mapMatch(1, 2) == ByteRange(1, 5)
              && mapper.mapMatch(3, 1) == ByteRange(5, 6),
          "UTF-16-Treffer werden auf exakte UTF-8-Bytes abgebildet");

    const QString deseretSmall = QString::fromUtf8("\xF0\x90\x90\xA8");
    CHECK(codepointLength(deseretSmall) == 1 && isWordCharacterAt(deseretSmall, 0),
          "Nicht-BMP-Buchstabe zaehlt als ein Wortzeichen");
    Editor *editor = newDoc(window, deseretSmall + QLatin1Char('x'));
    editor->setCursorPosition(0, 0);
    window.upperCase();
    CHECK(editor->text() == QString::fromUtf8("\xF0\x90\x90\x80") + QLatin1Char('X'),
          "Case-Konvertierung behandelt Nicht-BMP-Buchstaben korrekt");

    const QString emoji = QString::fromUtf8("\xF0\x9F\x98\x80");
    editor = newDoc(window, emoji + QStringLiteral("abc"));
    editor->setCursorPosition(0, 1);
    window.upperCase();
    CHECK(editor->text() == emoji + QStringLiteral("ABC"),
          "Worterkennung nach Emoji verwendet Codepoint-Indizes");

    editor = newDoc(window, emoji + QStringLiteral("abc\nnext"));
    editor->setSelection(0, 0, 0, 1);
    window.selectWholeLines(editor);
    CHECK(editor->selectedText() == emoji + QStringLiteral("abc"),
          "Ganze Zeilen auswaehlen korrumpiert Nicht-BMP-Text nicht");

    editor = newDoc(window, emoji + QStringLiteral("int x;\n"));
    window.applyLexer(editor, QStringLiteral("C++"));
    editor->setCursorPosition(0, 0);
    window.toggleLineComment();
    printf("info: Kommentartext=%s\n", editor->text().toUtf8().constData());
    CHECK(editor->text() == QStringLiteral("// ") + emoji + QStringLiteral("int x;\n"),
          "Zeilenkommentar erhaelt Nicht-BMP-Text und EOL");
}

static void testRegexNavigationCache(MainWindow &window)
{
    printf("== Search: Rückwärtsnavigation und Treffer-Cache ==\n");
    auto setCursorByte = [](Editor *editor, long position) {
        editor->SendScintilla(QsciScintillaBase::SCI_SETSELECTIONSTART, position);
        editor->SendScintilla(QsciScintillaBase::SCI_SETSELECTIONEND, position);
        editor->SendScintilla(QsciScintillaBase::SCI_SETCURRENTPOS, position);
    };
    Editor *editor = newDoc(window, QStringLiteral("a 1 a 22 a 333 a"));
    window.showFindDialog();
    FindReplaceDialog *dialog = window.findDialog;
    dialog->resetSearchRange();
    dialog->checkRegex->setChecked(true);
    dialog->checkCase->setChecked(false);
    dialog->checkWord->setChecked(false);
    dialog->editFind->setText(QStringLiteral("a\\s+\\d+"));
    setCursorByte(editor, editor->SendScintilla(QsciScintillaBase::SCI_GETLENGTH));
    QStringList backward;
    bool backwardOk = true;
    for (int i = 0; i < 3; ++i) {
        backwardOk = dialog->findFrom(true) && backwardOk;
        backward.append(editor->selectedText());
    }
    CHECK(backwardOk, "Drei rückwärtige Regex-Treffer werden gefunden");
    CHECK(backward == QStringList({QStringLiteral("a 333"), QStringLiteral("a 22"),
                                   QStringLiteral("a 1")}),
          "Rückwärtsregex wählt den jeweils letzten vorherigen Treffer");
    CHECK(!dialog->findFrom(true), "Rückwärtsregex stoppt am Dokumentanfang");

    dialog->resetSearchRange();
    setCursorByte(editor, 0);
    QStringList forward;
    bool forwardOk = true;
    for (int i = 0; i < 3; ++i) {
        forwardOk = dialog->findFrom(false) && forwardOk;
        forward.append(editor->selectedText());
    }
    CHECK(forwardOk, "Drei vorwärtige Regex-Treffer werden gefunden");
    CHECK(forward == QStringList({QStringLiteral("a 1"), QStringLiteral("a 22"),
                                  QStringLiteral("a 333")}),
          "Vorwärtsregex bleibt nach dem Cache in Dokumentreihenfolge");

    editor->setText(QStringLiteral("a 7 a 8"));
    setCursorByte(editor, editor->SendScintilla(QsciScintillaBase::SCI_GETLENGTH));
    CHECK(dialog->findFrom(true) && editor->selectedText() == QStringLiteral("a 8"),
          "Textänderung invalidiert den Regex-Cache");
    dialog->editFind->setText(QStringLiteral("a\\s+7"));
    setCursorByte(editor, editor->SendScintilla(QsciScintillaBase::SCI_GETLENGTH));
    CHECK(dialog->findFrom(true) && editor->selectedText() == QStringLiteral("a 7"),
          "Musteränderung invalidiert den Regex-Cache");

    editor = newDoc(window, QStringLiteral("a ").repeated(4000));
    dialog->resetSearchRange();
    dialog->editFind->setText(QStringLiteral("a"));
    setCursorByte(editor, editor->SendScintilla(QsciScintillaBase::SCI_GETLENGTH));
    CHECK(dialog->findFrom(true), "Regex-Cache wird mit 4000 Treffern initialisiert");
    QElapsedTimer timer;
    timer.start();
    bool repeatedOk = true;
    for (int i = 0; i < 100; ++i)
        repeatedOk = dialog->findFrom(true) && repeatedOk;
    const qint64 elapsed = timer.elapsed();
    printf("info: 100 cached Rückwärtsschritte: %lld ms\n",
           static_cast<long long>(elapsed));
    CHECK(repeatedOk && elapsed < 2000,
          "100 cached Rückwärtsschritte bleiben ohne spürbaren Lag");
    dialog->hide();
}

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("NppLX-search-test"));
    QApplication::setOrganizationName(QStringLiteral("NppLX-search-test"));
    QTemporaryDir settingsDir;
    if (!settingsDir.isValid())
        return 2;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir.path());
    QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, settingsDir.path());
    const QSettings nativeProbe(QSettings::NativeFormat, QSettings::UserScope,
                                QStringLiteral("NppLX"), QStringLiteral("NppLX"));
    CHECK(nativeProbe.fileName().startsWith(settingsDir.path() + QLatin1Char('/')),
          "NativeFormat-QSettings bleiben im temporären Verzeichnis");
    const QString root = QDir::cleanPath(QFileInfo(QString::fromUtf8(__FILE__)).absolutePath()
                                         + QStringLiteral("/.."));
    qputenv("NPPLX_I18N_PATH", QFile::encodeName(root + QStringLiteral("/i18n")));

    MainWindow window;
    window.show();
    QCoreApplication::processEvents();
    testLiteralBudget(window);
    testRegexVerbs(window);
    testPreviewAndReplacement();
    testCodepoints(window);
    testRegexNavigationCache(window);
    for (Editor *editor : window.editors)
        editor->setModified(false);
    window.findTimer->stop();
    window.findState.reset();
    window.actRunStop->trigger();
    window.closeAll();
    QCoreApplication::processEvents();
    printf("\n==== SEARCH-REGRESSION: %d Checks, %d Fehler ====\n", checks, failures);
    return failures ? 1 : 0;
}
