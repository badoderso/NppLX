// NppLX - tabbed text editor in the style of Notepad++ for Linux
// C++17 / Qt6 Widgets / QScintilla (Scintilla editing component)
// License: GPL-3.0-or-later. Independent reimplementation; not a
// part of Notepad++, and not endorsed by its maintainers.

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QCloseEvent>
#include <QColor>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDockWidget>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QFontDatabase>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPageLayout>
#include <QPageSize>
#include <QPdfWriter>
#include <QPalette>
#include <QPair>
#include <QPlainTextEdit>
#include <QPrintDialog>
#include <QPrinter>
#include <QProcess>
#include <QPushButton>
#include <QRegularExpression>
#include <QSettings>
#include <QShortcut>
#include <QSignalBlocker>
#include <QStandardPaths>
#include <QStatusBar>
#include <QStringDecoder>
#include <QStringList>
#include <QStyle>
#include <QTabWidget>
#include <QTextBrowser>
#include <QTextDocument>
#include <QTextStream>
#include <QTimer>
#include <QToolBar>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QVector>
#include <Qsci/qsciscintilla.h>

#include <algorithm>
#include <functional>
#include <unistd.h>

#include <QTemporaryDir>
#include <Qsci/qsciscintillabase.h>
#include <Qsci/qscilexer.h>
#include <Qsci/qscilexeravs.h>
#include <Qsci/qscilexerbash.h>
#include <Qsci/qscilexerbatch.h>
#include <Qsci/qscilexercmake.h>
#include <Qsci/qscilexercoffeescript.h>
#include <Qsci/qscilexercpp.h>
#include <Qsci/qscilexercsharp.h>
#include <Qsci/qscilexercss.h>
#include <Qsci/qscilexerd.h>
#include <Qsci/qscilexerdiff.h>
#include <Qsci/qscilexeredifact.h>
#include <Qsci/qscilexerfortran.h>
#include <Qsci/qscilexerfortran77.h>
#include <Qsci/qscilexerhex.h>
#include <Qsci/qscilexerhtml.h>
#include <Qsci/qscilexeridl.h>
#include <Qsci/qscilexerintelhex.h>
#include <Qsci/qscilexerjava.h>
#include <Qsci/qscilexerjavascript.h>
#include <Qsci/qscilexerjson.h>
#include <Qsci/qscilexerlua.h>
#include <Qsci/qscilexermakefile.h>
#include <Qsci/qscilexermarkdown.h>
#include <Qsci/qscilexermasm.h>
#include <Qsci/qscilexermatlab.h>
#include <Qsci/qscilexernasm.h>
#include <Qsci/qscilexeroctave.h>
#include <Qsci/qscilexerpascal.h>
#include <Qsci/qscilexerperl.h>
#include <Qsci/qscilexerpo.h>
#include <Qsci/qscilexerpostscript.h>
#include <Qsci/qscilexerpov.h>
#include <Qsci/qscilexerproperties.h>
#include <Qsci/qscilexerpython.h>
#include <Qsci/qscilexerruby.h>
#include <Qsci/qscilexerspice.h>
#include <Qsci/qscilexersql.h>
#include <Qsci/qscilexersrec.h>
#include <Qsci/qscilexertcl.h>
#include <Qsci/qscilexertekhex.h>
#include <Qsci/qscilexertex.h>
#include <Qsci/qscilexerverilog.h>
#include <Qsci/qscilexervhdl.h>
#include <Qsci/qscilexerxml.h>
#include <Qsci/qscilexeryaml.h>

#include "npplx_languages.h"

#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace {

const int MaxRecent = 10;
const int DefaultFontSize = 10;
const int MinFontSize = 6;
const int MaxFontSize = 40;

// ---------------------------------------------------------------------------
// Syntax color roles. Each role maps to a (dark, light) color pair.
// ---------------------------------------------------------------------------

QColor roleColor(const std::string &role, bool dark)
{
    static const std::unordered_map<std::string,
                                    std::pair<const char *, const char *>> M = {
        {"comment",   {"#6a9955", "#008000"}},
        {"string",    {"#ce9178", "#a31515"}},
        {"number",    {"#b5cea8", "#098658"}},
        {"keyword",   {"#569cd6", "#0000ff"}},
        {"type",      {"#4ec9b0", "#2b91af"}},
        {"operator",  {"#d4d4d4", "#000000"}},
        {"tag",       {"#569cd6", "#a31515"}},
        {"preproc",   {"#c586c0", "#0000ff"}},
        {"decorator", {"#d787d7", "#af00d7"}},
        {"error",     {"#f14c4c", "#cd3131"}},
        {"label",     {"#c586c0", "#800080"}},
        {"regex",     {"#d16969", "#811f3f"}},
        {"default",   {"#d4d4d4", "#000000"}},
    };
    const auto it = M.find(role);
    if (it == M.end())
        return QColor(dark ? "#d4d4d4" : "#000000");
    return QColor(dark ? it->second.first : it->second.second);
}

// Classify a Scintilla style of a lexer into a color role using the lexer's
// own style description ("Comment", "String", "Keyword", ...). This works
// generically for every QScintilla lexer, so all ~100 languages get a
// sensible dark-theme coloring without per-lexer style tables.
std::string roleForStyleDescription(const QString &desc)
{
    const QString d = desc.toLower();
    if (d.contains(QLatin1String("comment")) || d.contains(QLatin1String("doc comment")))
        return "comment";
    if (d.contains(QLatin1String("string")) || d.contains(QLatin1String("character"))
        || d.contains(QLatin1String("verbatim")) || d.contains(QLatin1String("triple")))
        return "string";
    if (d.contains(QLatin1String("number")))
        return "number";
    if (d.contains(QLatin1String("keyword")) || d.contains(QLatin1String("word")))
        return "keyword";
    if (d.contains(QLatin1String("class")) || d.contains(QLatin1String("type"))
        || d.contains(QLatin1String("interface")) || d.contains(QLatin1String("struct"))
        || d.contains(QLatin1String("enum")))
        return "type";
    if (d.contains(QLatin1String("operator")))
        return "operator";
    if (d.contains(QLatin1String("tag")) || d.contains(QLatin1String("attribute"))
        || d.contains(QLatin1String("entity")))
        return "tag";
    if (d.contains(QLatin1String("preprocessor")) || d.contains(QLatin1String("directive")))
        return "preproc";
    if (d.contains(QLatin1String("decorator")) || d.contains(QLatin1String("annotation")))
        return "decorator";
    if (d.contains(QLatin1String("error")) || d.contains(QLatin1String("bad")))
        return "error";
    if (d.contains(QLatin1String("label")))
        return "label";
    if (d.contains(QLatin1String("regex")))
        return "regex";
    return "default";
}

// ---------------------------------------------------------------------------
// Themes: each theme defines the editor colors plus the Qt palette colors
// used for menus, toolbars, docks and dialogs.
// ---------------------------------------------------------------------------

struct Theme {
    const char *key;
    const char *label;
    bool dark;
    QColor bg, fg, caret, caretLine, selBg, selFg, edge, foldFg, foldBg;
    QColor window, windowText, button, buttonText, highlight, base, text;
};

const std::vector<Theme> &themes()
{
    static const std::vector<Theme> T = {
        {"light", "Hell", false,
         QColor("#ffffff"), QColor("#000000"), QColor("#000000"),
         QColor("#f0f0f0"), QColor("#3399ff"), QColor("#ffffff"),
         QColor("#d0d0d0"), QColor("#666666"), QColor("#f0f0f0"),
         QColor("#f5f5f5"), QColor("#000000"), QColor("#e0e0e0"),
         QColor("#000000"), QColor("#3399ff"), QColor("#ffffff"),
         QColor("#000000")},
        {"dark", "Dunkel", true,
         QColor("#1e1e1e"), QColor("#d4d4d4"), QColor("#dcdcdc"),
         QColor("#2a2d2e"), QColor("#264f78"), QColor("#ffffff"),
         QColor("#3c3c3c"), QColor("#858585"), QColor("#252526"),
         QColor("#1e1e1e"), QColor("#d4d4d4"), QColor("#333333"),
         QColor("#d4d4d4"), QColor("#264f78"), QColor("#ffffff"),
         QColor("#d4d4d4")},
        {"monokai", "Monokai", true,
         QColor("#272822"), QColor("#f8f8f2"), QColor("#f8f8f0"),
         QColor("#3e3d32"), QColor("#49483e"), QColor("#f8f8f2"),
         QColor("#49483e"), QColor("#75715e"), QColor("#383830"),
         QColor("#272822"), QColor("#f8f8f2"), QColor("#3e3d32"),
         QColor("#f8f8f2"), QColor("#a6e22e"), QColor("#272822"),
         QColor("#f8f8f2")},
        {"dracula", "Dracula", true,
         QColor("#282a36"), QColor("#f8f8f2"), QColor("#f8f8f2"),
         QColor("#44475a"), QColor("#44475a"), QColor("#f8f8f2"),
         QColor("#6272a4"), QColor("#6272a4"), QColor("#21222c"),
         QColor("#282a36"), QColor("#f8f8f2"), QColor("#21222c"),
         QColor("#f8f8f2"), QColor("#bd93f9"), QColor("#282a36"),
         QColor("#f8f8f2")},
        {"nord", "Nord", true,
         QColor("#2e3440"), QColor("#d8dee9"), QColor("#eceff4"),
         QColor("#3b4252"), QColor("#434c5e"), QColor("#eceff4"),
         QColor("#4c566a"), QColor("#4c566a"), QColor("#3b4252"),
         QColor("#2e3440"), QColor("#d8dee9"), QColor("#3b4252"),
         QColor("#d8dee9"), QColor("#88c0d0"), QColor("#2e3440"),
         QColor("#d8dee9")},
        {"solarized-light", "Solarized Hell", false,
         QColor("#fdf6e3"), QColor("#586e75"), QColor("#073642"),
         QColor("#eee8d5"), QColor("#268bd2"), QColor("#fdf6e3"),
         QColor("#eee8d5"), QColor("#93a1a1"), QColor("#fdf6e3"),
         QColor("#fdf6e3"), QColor("#586e75"), QColor("#eee8d5"),
         QColor("#586e75"), QColor("#268bd2"), QColor("#fdf6e3"),
         QColor("#586e75")},
        {"gruvbox-dark", "Gruvbox Dunkel", true,
         QColor("#282828"), QColor("#ebdbb2"), QColor("#ebdbb2"),
         QColor("#32302f"), QColor("#504945"), QColor("#fbf1c7"),
         QColor("#3c3836"), QColor("#a89984"), QColor("#32302f"),
         QColor("#1d2021"), QColor("#ebdbb2"), QColor("#32302f"),
         QColor("#ebdbb2"), QColor("#504945"), QColor("#282828"),
         QColor("#ebdbb2")},
        {"gruvbox-light", "Gruvbox Hell", false,
         QColor("#fdfaf2"), QColor("#3c3836"), QColor("#3c3836"),
         QColor("#eee5cf"), QColor("#d5c4a1"), QColor("#282828"),
         QColor("#eee5cf"), QColor("#a89984"), QColor("#f2ecdc"),
         QColor("#f2ecdc"), QColor("#3c3836"), QColor("#eee5cf"),
         QColor("#3c3836"), QColor("#d5c4a1"), QColor("#fdfaf2"),
         QColor("#3c3836")},
        {"solarized-dark", "Solarized Dunkel", true,
         QColor("#002b36"), QColor("#839496"), QColor("#93a1a1"),
         QColor("#073642"), QColor("#268bd2"), QColor("#fdf6e3"),
         QColor("#073642"), QColor("#586e75"), QColor("#002b36"),
         QColor("#002b36"), QColor("#839496"), QColor("#073642"),
         QColor("#93a1a1"), QColor("#268bd2"), QColor("#002b36"),
         QColor("#839496")},
    };
    return T;
}

const Theme &themeByKey(const QString &key)
{
    for (const Theme &t : themes())
        if (key == QLatin1String(t.key))
            return t;
    return themes().front();
}

// Subtle app-wide stylesheet for dark themes (menus, tabs, docks, toolbar).
QString appStyleSheet(const Theme &t)
{
    // UI/UX spec: clean minimal look, hairline borders, concentric radii
    // (panels 10px, controls 6px with 8px padding), accent color, subtle
    // hover states. Palette follows the spec for light and dark mode.
    const bool dk = t.dark;
    const QString bg       = dk ? QStringLiteral("#141417") : QStringLiteral("#f5f5f7");
    const QString panel    = dk ? QStringLiteral("#1c1c20") : QStringLiteral("#ffffff");
    const QString panel2   = dk ? QStringLiteral("#26262b") : QStringLiteral("#ececf0");
    const QString hair     = dk ? QStringLiteral("rgba(255,255,255,0.12)")
                                : QStringLiteral("rgba(0,0,0,0.08)");
    const QString fg       = dk ? QStringLiteral("#f5f5f7") : QStringLiteral("#1d1d1f");
    const QString fg2      = dk ? QStringLiteral("#98989d") : QStringLiteral("#6e6e73");
    const QString accent   = dk ? QStringLiteral("#0a84ff") : QStringLiteral("#007aff");
    const QString hover    = dk ? QStringLiteral("rgba(255,255,255,0.08)")
                                : QStringLiteral("rgba(0,0,0,0.06)");
    const QString fontFam  = QStringLiteral(
        "\"Segoe UI\", \"Inter\", Roboto, \"Noto Sans\", sans-serif");
    return QStringLiteral(
        "QMainWindow, QDialog { background-color: %1; }"
        "QWidget { color: %4; font-family: %9; }"
        "QLabel { color: %4; }"
        "QMenuBar { background-color: %1; color: %4; padding: 2px; }"
        "QMenuBar::item { padding: 5px 10px; border-radius: 6px; }"
        "QMenuBar::item:selected { background-color: %8; }"
        "QMenu { background-color: %2; color: %4; border: 1px solid %6; "
        "border-radius: 8px; padding: 4px; }"
        "QMenu::item { padding: 6px 24px 6px 12px; border-radius: 6px; }"
        "QMenu::item:selected { background-color: %7; color: #ffffff; }"
        "QMenu::item:disabled { color: %5; }"
        "QMenu::separator { height: 1px; background: %6; margin: 4px 8px; }"
        "QToolBar { background-color: %1; border: none; spacing: 6px; padding: 4px 6px; }"
        "QToolButton { background-color: transparent; color: %4; border: none; "
        "border-radius: 6px; padding: 6px 8px; }"
        "QToolButton:hover { background-color: %8; }"
        "QToolButton:pressed { background-color: %7; color: #ffffff; }"
        "QToolButton:disabled { color: %5; }"
        "QToolButton[accent=\"run\"] { color: #30d158; }"
        "QToolButton[accent=\"run\"]:hover { background-color: rgba(48,209,88,0.15); }"
        "QToolButton[accent=\"stop\"] { color: #ff453a; }"
        "QToolButton[accent=\"stop\"]:hover { background-color: rgba(255,69,58,0.15); }"
        "QTabWidget::pane { border: 1px solid %6; border-top: none; border-radius: 0 0 8px 8px; }"
        "QTabBar::tab { background-color: transparent; color: %5; padding: 6px 14px; "
        "border: none; border-radius: 6px; margin-right: 2px; }"
        "QTabBar::tab:selected { background-color: %2; color: %4; }"
        "QTabBar::tab:hover:!selected { background-color: %8; }"
        "QDockWidget { color: %4; }"
        "QDockWidget::title { background-color: %2; color: %4; padding: 6px 10px; "
        "border-radius: 6px; font-weight: 600; }"
        "QStatusBar { background-color: %1; color: %5; border-top: 1px solid %6; }"
        "QStatusBar QLabel { color: %5; }"
        "QLineEdit, QPlainTextEdit, QTreeWidget, QTextBrowser { background-color: %2; "
        "color: %4; border: 1px solid %6; border-radius: 6px; padding: 4px; }"
        "QLineEdit:focus, QPlainTextEdit:focus, QTextBrowser:focus { border: 1px solid %7; }"
        "QPushButton { background-color: %3; color: %4; border: 1px solid %6; "
        "border-radius: 6px; padding: 6px 14px; }"
        "QPushButton:hover { background-color: %8; border-color: %7; }"
        "QPushButton:pressed { background-color: %7; color: #ffffff; }"
        "QPushButton:disabled { color: %5; background-color: %3; }"
        "QCheckBox { color: %4; spacing: 6px; }"
        "QCheckBox::indicator { width: 16px; height: 16px; border-radius: 4px; "
        "border: 1px solid %6; background-color: %2; }"
        "QCheckBox::indicator:checked { background-color: %7; border-color: %7; }"
        "QToolTip { background-color: %2; color: %4; border: 1px solid %6; "
        "border-radius: 6px; padding: 4px 8px; }"
        ).arg(bg, panel, panel2, fg, fg2, hair, accent, hover, fontFam);
}

// Create the QScintilla lexer for a registry language name.
QsciLexer *makeLexer(const QString &name, QObject *parent)
{
    const npplx::LangDef *def = npplx::findByName(name);
    if (!def)
        return nullptr;
    using npplx::Lex;
    switch (def->lexer) {
    case Lex::CPP:         return new QsciLexerCPP(parent);
    case Lex::Python:      return new QsciLexerPython(parent);
    case Lex::Java:        return new QsciLexerJava(parent);
    case Lex::CSharp:      return new QsciLexerCSharp(parent);
    case Lex::JavaScript:  return new QsciLexerJavaScript(parent);
    case Lex::HTML:        return new QsciLexerHTML(parent);
    case Lex::XML:         return new QsciLexerXML(parent);
    case Lex::CSS:         return new QsciLexerCSS(parent);
    case Lex::Bash:        return new QsciLexerBash(parent);
    case Lex::SQL:         return new QsciLexerSQL(parent);
    case Lex::Properties:  return new QsciLexerProperties(parent);
    case Lex::Makefile:    return new QsciLexerMakefile(parent);
    case Lex::Lua:         return new QsciLexerLua(parent);
    case Lex::Ruby:        return new QsciLexerRuby(parent);
    case Lex::Pascal:      return new QsciLexerPascal(parent);
    case Lex::Diff:        return new QsciLexerDiff(parent);
    case Lex::JSON:        return new QsciLexerJSON(parent);
    case Lex::YAML:        return new QsciLexerYAML(parent);
    case Lex::Markdown:    return new QsciLexerMarkdown(parent);
    case Lex::CMake:       return new QsciLexerCMake(parent);
    case Lex::Batch:       return new QsciLexerBatch(parent);
    case Lex::Perl:        return new QsciLexerPerl(parent);
    case Lex::TCL:         return new QsciLexerTCL(parent);
    case Lex::D:           return new QsciLexerD(parent);
    case Lex::Fortran:     return new QsciLexerFortran(parent);
    case Lex::Fortran77:   return new QsciLexerFortran77(parent);
    case Lex::Matlab:      return new QsciLexerMatlab(parent);
    case Lex::Octave:      return new QsciLexerOctave(parent);
    case Lex::PostScript:  return new QsciLexerPostScript(parent);
    case Lex::POV:         return new QsciLexerPOV(parent);
    case Lex::Spice:       return new QsciLexerSpice(parent);
    case Lex::TeX:         return new QsciLexerTeX(parent);
    case Lex::Verilog:     return new QsciLexerVerilog(parent);
    case Lex::VHDL:        return new QsciLexerVHDL(parent);
    case Lex::Asm:         return new QsciLexerNASM(parent);   // GAS: NASM lexer is the closest concrete one
    case Lex::NASM:        return new QsciLexerNASM(parent);
    case Lex::MASM:        return new QsciLexerMASM(parent);
    case Lex::Hex:         return new QsciLexerIntelHex(parent); // plain hex: Intel-HEX lexer is the closest concrete one
    case Lex::IntelHex:    return new QsciLexerIntelHex(parent);
    case Lex::TekHex:      return new QsciLexerTekHex(parent);
    case Lex::SRec:        return new QsciLexerSRec(parent);
    case Lex::CoffeeScript:return new QsciLexerCoffeeScript(parent);
    case Lex::IDL:         return new QsciLexerIDL(parent);
    case Lex::AVS:         return new QsciLexerAVS(parent);
    case Lex::None:        break;
    }
    return nullptr;
}

// Detect the language of a file path via the central registry.
QString langForPath(const QString &path)
{
    const npplx::LangDef *def = npplx::findByPath(path);
    return def ? QLatin1String(def->name) : QString();
}

QString resolveMonoFamily()
{
    const QStringList candidates = {
        QStringLiteral("DejaVu Sans Mono"),
        QStringLiteral("JetBrains Mono"),
        QStringLiteral("Fira Code"),
        QStringLiteral("Liberation Mono"),
        QStringLiteral("Noto Sans Mono"),
        QStringLiteral("Ubuntu Mono"),
        QStringLiteral("Consolas"),
        QStringLiteral("Menlo"),
        QStringLiteral("Courier New"),
    };
    const QStringList families = QFontDatabase::families();
    for (const QString &family : candidates)
        if (families.contains(family))
            return family;
    return QStringLiteral("Monospace");
}

} // namespace

// ---------------------------------------------------------------------------
// Editor (counterpart of ScintillaEditView in the original)
// ---------------------------------------------------------------------------

class Editor : public QsciScintilla
{
public:
    explicit Editor(QWidget *parent = nullptr)
        : QsciScintilla(parent)
    {
        setUtf8(true);
        setCaretLineVisible(true);
        setAutoIndent(true);
        setTabIndents(true);
        setBackspaceUnindents(true);
        setIndentationsUseTabs(false);
        setTabWidth(4);
        setEdgeColumn(100);
        setEdgeMode(QsciScintilla::EdgeLine);
        setBraceMatching(QsciScintilla::SloppyBraceMatch);
        setMarginType(0, QsciScintilla::NumberMargin);
        setMarginLineNumbers(0, true);
        setMarginType(1, QsciScintilla::SymbolMargin);
        setMarginSensitivity(1, true);
        setMarginType(2, QsciScintilla::SymbolMargin);   // bookmark margin
        setMarginSensitivity(2, true);
        bmMarker = markerDefine(QsciScintilla::Bookmark);
        setFolding(QsciScintilla::BoxedTreeFoldStyle);
        setAutoCompletionSource(QsciScintilla::AcsDocument);
        setAutoCompletionThreshold(2);
    }

    QString filepath;      // empty = untitled
    QString encoding = QStringLiteral("utf-8");
    QString lang;          // empty = normal text
    int bmMarker = -1;     // marker number of the bookmarks on margin 2

    QString baseName() const
    {
        return filepath.isEmpty()
            ? QStringLiteral("Unbenannt")
            : QFileInfo(filepath).fileName();
    }

    QString displayTitle() const
    {
        return (isModified() ? QStringLiteral("* ") : QString()) + baseName();
    }

    void detectEol(const QString &text)
    {
        QsciScintilla::EolMode mode = QsciScintilla::EolUnix;
        if (text.contains(QLatin1String("\r\n")))
            mode = QsciScintilla::EolWindows;
        else if (text.contains(QLatin1Char('\r')))
            mode = QsciScintilla::EolMac;
        setEolMode(mode);
    }

    static QString eolName(QsciScintilla::EolMode mode)
    {
        switch (mode) {
        case QsciScintilla::EolWindows: return QStringLiteral("Windows");
        case QsciScintilla::EolMac:     return QStringLiteral("Mac");
        default:                        return QStringLiteral("Unix");
        }
    }
};

// ---------------------------------------------------------------------------
// Find/Replace (counterpart of FindReplaceDlg in the original)
// ---------------------------------------------------------------------------

class MainWindow;

class FindReplaceDialog : public QDialog
{
public:
    explicit FindReplaceDialog(MainWindow *main);

    QLineEdit *editFind;
    QLineEdit *editReplace;
    QCheckBox *checkCase;
    QCheckBox *checkWord;
    QCheckBox *checkRegex;
    QCheckBox *checkHighlight;
    QCheckBox *checkSelection;
    QLabel *labelCount;

    void findFrom(bool backward);
    void replaceOne();
    void replaceAll();
    void updateCount();
    void refreshHighlight();

private:
    MainWindow *main;
    QSettings opts;
    void loadOpts();
    void saveOpts();
};

// ---------------------------------------------------------------------------
// Markdown renderer and PDF output (own implementation, no external
// dependencies; the HTML targets the rich-text rendering of QTextDocument)
// ---------------------------------------------------------------------------

static QString mdEscape(const QString &s)
{
    QString r(s);
    r.replace(QLatin1Char('&'), QLatin1String("&amp;"));
    r.replace(QLatin1Char('<'), QLatin1String("&lt;"));
    r.replace(QLatin1Char('>'), QLatin1String("&gt;"));
    r.replace(QLatin1Char('"'), QLatin1String("&quot;"));
    return r;
}

// Inline elements: code spans are protected by placeholders first,
// then images (rendered as a hint), links, bold, italic, strikethrough.
static QString mdInlinePass(QString s)
{
    QStringList codeSpans;
    {
        static const QRegularExpression re(
            QStringLiteral("(`+)(.*?)\\1"),
            QRegularExpression::DotMatchesEverythingOption);
        QRegularExpressionMatch m = re.match(s);
        for (int guard = 0; m.hasMatch() && guard < 400; ++guard) {
            codeSpans.append(mdEscape(m.captured(2)));
            s.replace(m.capturedStart(),
                      m.capturedEnd() - m.capturedStart(),
                      QStringLiteral("\x01CS%1\x02").arg(codeSpans.size() - 1));
            m = re.match(s);
        }
    }

    s = mdEscape(s);

    if (s.contains(QStringLiteral("!["))) {
        static const QRegularExpression img(
            QStringLiteral("!\\[([^\\]]*)\\]\\(([^)\\s]+)\\)"));
        s.replace(img, QStringLiteral("<i>[Bild: \\1]</i>"));
    }
    if (s.contains(QLatin1String("]("))) {
        static const QRegularExpression link(
            QStringLiteral("\\[([^\\]]+)\\]\\(([^)\\s]+)\\)"));
        s.replace(link, QStringLiteral("<a href=\"\\2\">\\1</a>"));
    }
    if (s.contains(QLatin1String("http"))) {
        static const QRegularExpression autoLink(
            QStringLiteral("(^|\\s)(https?://[^\\s<]+)"));
        s.replace(autoLink, QStringLiteral("\\1<a href=\"\\2\">\\2</a>"));
    }
    s.replace(QRegularExpression(QStringLiteral("\\*\\*(.+?)\\*\\*")),
              QStringLiteral("<b>\\1</b>"));
    s.replace(QRegularExpression(QStringLiteral("__(.+?)__")),
              QStringLiteral("<b>\\1</b>"));
    s.replace(QRegularExpression(
                  QStringLiteral("\\*([^*\\s][^*]*?)\\*")),
              QStringLiteral("<i>\\1</i>"));
    s.replace(QRegularExpression(
                  QStringLiteral("(^|\\W)_([^_]+)_(?=\\W|$)")),
              QStringLiteral("\\1<i>\\2</i>"));
    s.replace(QRegularExpression(QStringLiteral("~~(.+?)~~")),
              QStringLiteral("<s>\\1</s>"));

    for (int i = 0; i < codeSpans.size(); ++i)
        s.replace(QStringLiteral("\x01CS%1\x02").arg(i),
                  QStringLiteral("<code>%1</code>").arg(codeSpans.at(i)));

    s.replace(QLatin1Char('\n'), QStringLiteral("<br>"));
    return s;
}

static QString markdownToHtml(const QString &md, int depth = 0)
{
    if (depth > 16)   // cap recursion: deeply nested blockquotes must not
        return mdEscape(md);   // overflow the stack on untrusted input
    QStringList lines;
    for (const QString &raw : md.split(QLatin1Char('\n'))) {
        QString ln(raw);
        while (!ln.isEmpty() && ln.endsWith(QLatin1Char('\r')))
            ln.chop(1);
        lines.append(ln);
    }

    QString out;
    QString para;
    QStringList quoteLines;
    QStringList tbl;
    QString codeBuf;
    bool inUl = false;
    bool inOl = false;
    bool inCode = false;

    auto flushPara = [&]() {
        if (!para.isEmpty()) {
            out += QStringLiteral("<p>%1</p>\n").arg(mdInlinePass(para));
            para.clear();
        }
    };
    auto flushLists = [&]() {
        if (inUl) { out += QStringLiteral("</ul>\n"); inUl = false; }
        if (inOl) { out += QStringLiteral("</ol>\n"); inOl = false; }
    };
    auto flushQuote = [&]() {
        if (!quoteLines.isEmpty()) {
            out += QStringLiteral("<blockquote>%1</blockquote>\n")
                       .arg(markdownToHtml(quoteLines.join(QLatin1Char('\n')),
                                           depth + 1));
            quoteLines.clear();
        }
    };
    auto flushCode = [&]() {
        if (!codeBuf.isEmpty() || inCode) {
            out += QStringLiteral("<pre><code>%1</code></pre>\n").arg(codeBuf);
            codeBuf.clear();
            inCode = false;
        }
    };
    auto flushTable = [&]() {
        if (tbl.isEmpty())
            return;
        out += QStringLiteral(
                   "<table border=\"1\" cellspacing=\"0\" cellpadding=\"4\" "
                   "width=\"100%\">");
        for (int i = 0; i < tbl.size(); ++i) {
            QStringList cells = tbl.at(i).split(QLatin1Char('|'));
            if (!cells.isEmpty() && cells.first().trimmed().isEmpty())
                cells.removeFirst();
            if (!cells.isEmpty() && cells.last().trimmed().isEmpty())
                cells.removeLast();
            out += QStringLiteral("<tr>");
            const bool head = (i == 0);
            for (const QString &cell : cells) {
                const QString body = mdInlinePass(cell.trimmed());
                out += head ? QStringLiteral("<th>%1</th>").arg(body)
                            : QStringLiteral("<td>%1</td>").arg(body);
            }
            out += QStringLiteral("</tr>");
        }
        out += QStringLiteral("</table>\n");
        tbl.clear();
    };
    auto flushAll = [&]() {
        flushPara();
        flushLists();
        flushQuote();
        flushTable();
    };

    static const QRegularExpression headingRe(
        QStringLiteral("^\\s{0,3}(#{1,6})\\s+(.*\\S)\\s*#*$"));
    static const QRegularExpression hrRe(
        QStringLiteral("^\\s{0,3}(?:(?:\\*\\s*){3,}|(?:-\\s*){3,}|"
                       "(?:_\\s*){3,})$"));
    static const QRegularExpression ulRe(
        QStringLiteral("^\\s*[-*+]\\s+(.*)$"));
    static const QRegularExpression olRe(
        QStringLiteral("^\\s*[0-9]+[.)]\\s+(.*)$"));
    static const QRegularExpression quoteRe(
        QStringLiteral("^\\s*>\\s?(.*)$"));
    static const QRegularExpression tblSepRe(
        QStringLiteral("^\\s*\\|?\\s*:?-{1,}:?\\s*"
                       "(?:\\|\\s*:?-{1,}:?\\s*)*\\|?\\s*$"));

    for (int i = 0; i < lines.size(); ++i) {
        const QString ln = lines.at(i);

        if (inCode) {
            if (ln.startsWith(QLatin1String("```"))
                || ln.startsWith(QLatin1String("~~~"))) {
                flushCode();
            } else {
                if (!codeBuf.isEmpty())
                    codeBuf += QLatin1Char('\n');
                codeBuf += mdEscape(ln);
            }
            continue;
        }
        if (ln.startsWith(QLatin1String("```"))
            || ln.startsWith(QLatin1String("~~~"))) {
            flushAll();
            inCode = true;
            continue;
        }

        QRegularExpressionMatch m = headingRe.match(ln);
        if (m.hasMatch()) {
            flushAll();
            const int level = m.captured(1).size();
            QString head = m.captured(2);
            static const QRegularExpression closingHashes(
                QStringLiteral("\\s+#+\\s*$"));
            head.remove(closingHashes);
            out += QStringLiteral("<h%1>%2</h%1>\n")
                       .arg(level)
                       .arg(mdInlinePass(head));
            continue;
        }

        if (hrRe.match(ln).hasMatch()) {
            flushAll();
            out += QStringLiteral("<hr>\n");
            continue;
        }

        m = quoteRe.match(ln);
        if (m.hasMatch() && ln.trimmed() != QLatin1String(">")) {
            flushPara();
            flushLists();
            quoteLines.append(m.captured(1));
            continue;
        }

        // Table block: header row, then separator row, then data rows
        if (tbl.isEmpty() && ln.contains(QLatin1Char('|'))
            && i + 1 < lines.size()
            && tblSepRe.match(lines.at(i + 1)).hasMatch()) {
            flushPara();
            flushLists();
            tbl.append(ln);
            ++i; // skip the separator row
            continue;
        }
        if (!tbl.isEmpty() && ln.contains(QLatin1Char('|'))) {
            flushPara();
            tbl.append(ln);
            continue;
        }
        flushTable();

        if (ln.trimmed().isEmpty()) {
            flushPara();
            flushLists();
            flushQuote();
            continue;
        }

        m = ulRe.match(ln);
        if (m.hasMatch()) {
            flushPara();
            flushQuote();
            if (!inUl) {
                flushLists();
                out += QStringLiteral("<ul>\n");
                inUl = true;
            }
            QString body = m.captured(1);
            if (body == QLatin1String("[ ]"))
                body = QStringLiteral("\u2610");
            else if (body.startsWith(QLatin1String("[ ] ")))
                body = QStringLiteral("\u2610 ") + body.mid(4);
            else if (body.compare(QLatin1String("[x]"), Qt::CaseInsensitive) == 0)
                body = QStringLiteral("\u2611");
            else if (body.startsWith(QLatin1String("[x] "), Qt::CaseInsensitive))
                body = QStringLiteral("\u2611 ") + body.mid(4);
            out += QStringLiteral("<li>%1</li>\n").arg(mdInlinePass(body));
            continue;
        }

        m = olRe.match(ln);
        if (m.hasMatch()) {
            flushPara();
            flushQuote();
            if (!inOl) {
                flushLists();
                out += QStringLiteral("<ol>\n");
                inOl = true;
            }
            out += QStringLiteral("<li>%1</li>\n").arg(mdInlinePass(m.captured(1)));
            continue;
        }

        if (!quoteLines.isEmpty())
            flushQuote();
        if (!para.isEmpty())
            para += QLatin1Char('\n');
        para += ln;
    }

    flushCode();
    flushAll();
    return out;
}

// Print/PDF-friendly base CSS: dark text on light paper, nicer typography.
static QString mdCss()
{
    return QStringLiteral(
        "body { font-family: system-ui, sans-serif; font-size: 10.5pt; color: #1d1d1f; }\\n"
        "h1 { font-size: 20pt; font-weight: 700; margin-top: 18pt; margin-bottom: 8pt; }\\n"
        "h2 { font-size: 16pt; font-weight: 700; margin-top: 16pt; margin-bottom: 6pt; }\\n"
        "h3 { font-size: 13pt; font-weight: 700; margin-top: 12pt; margin-bottom: 4pt; }\\n"
        "h4 { font-size: 11.5pt; font-weight: 700; }\\n"
        "h5 { font-size: 10.5pt; font-weight: 700; }\\n"
        "h6 { font-size: 10pt; font-weight: 700; }\\n"
        "code { font-family: monospace; font-size: 9.5pt; background-color: #f0f0f2; }\\n"
        "pre { font-family: monospace; font-size: 9.5pt; background-color: #f5f5f7; "
        "border: 1px solid #e0e0e4; margin-top: 6pt; margin-bottom: 6pt; }\\n"
        "blockquote { color: #6e6e73; border-left: 3px solid #d0d0d4; margin-left: 6pt; }\\n"
        "a { color: #007aff; }\\n"
        "th { background-color: #efeff1; }\\n"
        "hr { border: none; border-top: 1px solid #d8d8dc; }\\n");
}

// Live-preview CSS: theme-aware, so text is always readable on the themed
// background (fixes invisible light-on-white text in dark themes).
static QString mdPreviewCss(const Theme &t)
{
    const QString fg     = t.fg.name();
    const QString bg     = t.bg.name();
    const QString sec    = t.dark ? QStringLiteral("#98989d") : QStringLiteral("#6e6e73");
    const QString accent = t.dark ? QStringLiteral("#0a84ff") : QStringLiteral("#007aff");
    const QString codeBg = t.dark ? QStringLiteral("#26262b") : QStringLiteral("#f0f0f2");
    const QString hair   = t.dark ? QStringLiteral("#3a3a40") : QStringLiteral("#d8d8dc");
    const QString thBg   = t.dark ? QStringLiteral("#2c2c31") : QStringLiteral("#efeff1");
    return QStringLiteral(
        "body { font-family: system-ui, sans-serif; font-size: 10.5pt; color: %1; background-color: %2; }\\n"
        "h1 { font-size: 20pt; font-weight: 700; margin-top: 18pt; margin-bottom: 8pt; color: %1; }\\n"
        "h2 { font-size: 16pt; font-weight: 700; margin-top: 16pt; margin-bottom: 6pt; color: %1; }\\n"
        "h3 { font-size: 13pt; font-weight: 700; margin-top: 12pt; margin-bottom: 4pt; color: %1; }\\n"
        "h4 { font-size: 11.5pt; font-weight: 700; color: %1; }\\n"
        "h5 { font-size: 10.5pt; font-weight: 700; color: %1; }\\n"
        "h6 { font-size: 10pt; font-weight: 700; color: %1; }\\n"
        "code { font-family: monospace; font-size: 9.5pt; background-color: %5; color: %1; }\\n"
        "pre { font-family: monospace; font-size: 9.5pt; background-color: %5; color: %1; "
        "border: 1px solid %7; margin-top: 6pt; margin-bottom: 6pt; }\\n"
        "blockquote { color: %3; border-left: 3px solid %7; margin-left: 6pt; }\\n"
        "a { color: %4; }\\n"
        "th { background-color: %8; color: %1; }\\n"
        "hr { border: none; border-top: 1px solid %7; }\\n")
        .arg(fg, bg, sec, accent, codeBg, hair, thBg);
}

static QString plainTextHtml(const QString &text)
{
    return QStringLiteral("<pre>%1</pre>").arg(mdEscape(text));
}

// Best-effort reader: strip the BOM, prefer UTF-8, otherwise Latin-1.
static QString readTextFileBest(const QString &path, QString *errOut = nullptr)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (errOut)
            *errOut = file.errorString();
        return QString();
    }
    QByteArray raw = file.readAll();
    if (raw.startsWith("\xEF\xBB\xBF"))
        raw.remove(0, 3);
    QStringDecoder decoder(QStringConverter::Utf8,
                           QStringConverter::Flag::Stateless);
    QString text = decoder.decode(raw);
    if (decoder.hasError())
        return QString::fromLatin1(raw);
    return text;
}

static bool writePdfFromHtml(const QString &html, const QString &css,
                             const QString &outPath, QString *errOut)
{
    QPdfWriter pdf(outPath);
    QPageLayout lay(QPageSize(QPageSize::A4), QPageLayout::Portrait,
                    QMarginsF(18.0, 15.0, 18.0, 15.0),
                    QPageLayout::Millimeter);
    pdf.setPageLayout(lay);

    QTextDocument doc;
    if (!css.isEmpty())
        doc.setDefaultStyleSheet(css);
    doc.setHtml(html);
    doc.setPageSize(lay.paintRectPixels(pdf.resolution()).size());
    doc.print(&pdf);

    if (!QFile::exists(outPath)) {
        if (errOut)
            *errOut = QStringLiteral("Ziel-PDF wurde nicht erzeugt.");
        return false;
    }
    return true;
}

// Command-line converter: npplx --to-pdf <input> [output] [--plain]
static int convertToPdfCli(const QString &inPath, const QString &outPath,
                           bool plain)
{
    QString err;
    const QString text = readTextFileBest(inPath, &err);
    if (!err.isEmpty()) {
        QTextStream(stderr) << "Fehler beim Lesen: " << err << "\n";
        return 1;
    }

    const QString suffix = QFileInfo(inPath).suffix().toLower();
    const bool isMd = !plain
                      && (suffix == QLatin1String("md")
                          || suffix == QLatin1String("markdown")
                          || suffix == QLatin1String("mdown")
                          || suffix == QLatin1String("mkd"));

    QString html;
    QString css;
    if (isMd) {
        html = markdownToHtml(text);
        css = mdCss();
    } else {
        html = plainTextHtml(text);
        css = QStringLiteral("pre { font-family: monospace; font-size: 10pt; }");
    }

    if (writePdfFromHtml(html, css, outPath, &err)) {
        QTextStream(stdout) << "PDF erstellt: " << outPath << "\n";
        return 0;
    }
    QTextStream(stderr) << "Fehler beim PDF-Export: " << err << "\n";
    return 1;
}

// ---------------------------------------------------------------------------
// Main window (counterpart of the buffer/dock management of the original)
// ---------------------------------------------------------------------------

class MainWindow : public QMainWindow
{
public:
    explicit MainWindow(QWidget *parent = nullptr)
        : QMainWindow(parent)
        , settings(QStringLiteral("NppLX"), QStringLiteral("NppLX"))
    {
        fontSize = settings.value(QStringLiteral("view/fontsize"),
                                 DefaultFontSize).toInt();
        font.setPointSize(fontSize);
        flagLineno = settings.value(QStringLiteral("view/lineno"), true).toBool();
        flagWrap   = settings.value(QStringLiteral("view/wrap"), false).toBool();
        flagWs     = settings.value(QStringLiteral("view/whitespace"), false).toBool();
        flagGuides = settings.value(QStringLiteral("view/indentguides"), false).toBool();
        themeKey   = settings.value(QStringLiteral("view/theme"),
                                    QStringLiteral("light")).toString();
        if (themeKey == QLatin1String("dark") || themeKey == QLatin1String("true"))
            themeKey = QStringLiteral("dark");   // migrate old boolean setting
        dark       = themeByKey(themeKey).dark;
        runEnabled = settings.value(QStringLiteral("run/enabled"), false).toBool();
        runContainer = settings.value(QStringLiteral("run/container"), false).toBool();

        setWindowTitle(QStringLiteral("NppLX"));
        resize(1000, 680);

        tabs = new QTabWidget(this);
        tabs->setTabsClosable(true);
        tabs->setMovable(true);
        tabs->setDocumentMode(false);
        connect(tabs, &QTabWidget::tabCloseRequested, this, &MainWindow::closeTab);
        connect(tabs, &QTabWidget::currentChanged, this, [this](int){ onTabChanged(); });
        setCentralWidget(tabs);

        buildDocks();
        buildMenus();
        applyDockTheme();
        updateRunVisibility();

        labelPos  = new QLabel(this);
        labelLen  = new QLabel(this);
        labelInfo = new QLabel(this);
        for (QLabel *label : {labelPos, labelLen, labelInfo}) {
            label->setContentsMargins(8, 0, 8, 0);
            statusBar()->addPermanentWidget(label);
        }

        font.setFamily(resolveMonoFamily());
        QApplication::setPalette(paletteFor(themeByKey(themeKey)));
        qApp->setStyleSheet(appStyleSheet(themeByKey(themeKey)));

        const QByteArray geo = settings.value(
            QStringLiteral("window/geometry")).toByteArray();
        if (!geo.isEmpty())
            restoreGeometry(geo);

        restoreSession();
        if (tabs->count() == 0)
            newDocument();
        else
            onTabChanged();

        auto *nextTab = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Tab")), this);
        connect(nextTab, &QShortcut::activated, this, [this]{ cycleTab(1); });
        auto *prevTab = new QShortcut(
            QKeySequence(QStringLiteral("Ctrl+Shift+Tab")), this);
        connect(prevTab, &QShortcut::activated, this, [this]{ cycleTab(-1); });
    }

    QSettings settings;
    QFont font;
    bool dark = false;
    QString themeKey = QStringLiteral("light");
    bool runEnabled = false;
    bool runContainer = false;
    bool flagLineno = true;
    bool flagWrap = false;
    bool flagWs = false;
    bool flagGuides = false;
    int fontSize = DefaultFontSize;
    int newCounter = 0;

    QTabWidget *tabs = nullptr;
    QLabel *labelPos = nullptr;
    QLabel *labelLen = nullptr;
    QLabel *labelInfo = nullptr;
    QVector<Editor *> editors;
    QMenu *recentMenu = nullptr;
    FindReplaceDialog *findDialog = nullptr;
    QDockWidget *dockMd = nullptr;
    QTextBrowser *mdView = nullptr;
    QTimer *mdTimer = nullptr;
    QDockWidget *dockResults = nullptr;
    QTreeWidget *resultsTree = nullptr;
    QLabel *resultsHeader = nullptr;
    QAction *actMdDock = nullptr;
    QDockWidget *dockOut = nullptr;
    QPlainTextEdit *outView = nullptr;
    QLabel *outHeader = nullptr;
    QProcess *runProc = nullptr;
    QTemporaryDir *runTempDir = nullptr;
    QAction *actRun = nullptr;
    QAction *actRunStop = nullptr;
    QAction *actRunEnabled = nullptr;
    QAction *actRunContainer = nullptr;

    QColor themeBg() const { return themeByKey(themeKey).bg; }
    QColor themeFg() const { return themeByKey(themeKey).fg; }

    // ----------------------------------------------------------------- Access

    Editor *currentEditor() const
    {
        return static_cast<Editor *>(tabs->currentWidget());
    }

    // --------------------------------------------------------- Editor setup

    void configureEditor(Editor *ed)
    {
        ed->setFont(font);
        ed->setMarginLineNumbers(0, flagLineno);
        ed->setMarginWidth(0, ed->fontMetrics().horizontalAdvance(
                                 QStringLiteral("000000")) + 12);
        ed->setMarginWidth(1, 18);
        ed->setMarginWidth(2, 16);
        ed->setWrapMode(flagWrap ? QsciScintilla::WrapWord
                                 : QsciScintilla::WrapNone);
        ed->SendScintilla(QsciScintillaBase::SCI_SETVIEWWS, flagWs ? 1 : 0);
        ed->SendScintilla(QsciScintillaBase::SCI_SETINDENTATIONGUIDES,
                          flagGuides ? 3 : 0);
        applyColors(ed);

        connect(ed, &QsciScintilla::modificationChanged, this,
                [this](bool){ refreshTabLabels(); updateWindowTitle(); });
        connect(ed, &QsciScintilla::cursorPositionChanged, this,
                [this](int, int){ updateStatus(); });
        connect(ed, &QsciScintilla::textChanged, this, [this]{
            updateStatus();
            if (mdTimer)
                mdTimer->start();
        });
        connect(ed, &QsciScintilla::marginClicked, this,
                [this, ed](int margin, int line, Qt::KeyboardModifiers) {
                    if (margin == 1) {
                        ed->SendScintilla(QsciScintillaBase::SCI_TOGGLEFOLD,
                                          static_cast<long>(line));
                    } else if (margin == 2) {
                        toggleBookmarkAt(ed, line);
                    }
                });
    }

    void applyColors(Editor *ed)
    {
        const Theme &th = themeByKey(themeKey);
        const QColor paper   = th.bg;
        const QColor def     = th.fg;
        const QColor caret   = th.caret;
        const QColor caretln = th.caretLine;
        const QColor selBg   = th.selBg;
        const QColor selFg   = th.selFg;
        const QColor edge    = th.edge;
        const QColor foldFg  = th.foldFg;
        const QColor foldBg  = th.foldBg;

        ed->setPaper(paper);
        ed->setColor(def);
        ed->setCaretForegroundColor(caret);
        ed->setCaretLineBackgroundColor(caretln);
        ed->setCaretLineVisible(true);
        ed->setSelectionBackgroundColor(selBg);
        ed->setSelectionForegroundColor(selFg);
        ed->setEdgeColor(edge);
        applyLexer(ed, ed->lang);
        // Margin (Zeilennummern/Folding) in exakt der Editor-Farbe halten.
        // WICHTIG: nach applyLexer(), sonst ueberschreibt der Lexer (setPaper(-1))
        // den STYLE_LINENUMBER wieder.
        ed->setFoldMarginColors(foldFg, paper);   // nahtlos: gleiche Farbe wie Editor
        ed->setMarginsBackgroundColor(paper);
        ed->setMarginsForegroundColor(foldFg);
        ed->SendScintilla(QsciScintillaBase::SCI_STYLESETBACK,
                          QsciScintillaBase::STYLE_LINENUMBER,
                          static_cast<long>(paper.rgb()));
        ed->SendScintilla(QsciScintillaBase::SCI_STYLESETFORE,
                          QsciScintillaBase::STYLE_LINENUMBER,
                          static_cast<long>(foldFg.rgb()));
    }

    void applyLexer(Editor *ed, const QString &lang)
    {
        ed->lang = lang;
        updateRunVisibility();
        QsciLexer *old = ed->lexer();
        QsciLexer *lex = lang.isEmpty() ? nullptr : makeLexer(lang, ed);
        ed->setLexer(lex);
        if (lex) {
            lex->setFont(font);
            if (dark) {
                lex->setColor(themeFg(), -1);
                lex->setPaper(themeBg(), -1);
                // generic per-style coloring driven by the lexer's own
                // style descriptions -> works for every registered language
                for (int style = 0; style < 128; ++style) {
                    const QString desc = lex->description(style);
                    if (desc.isEmpty())
                        continue;
                    lex->setColor(
                        roleColor(roleForStyleDescription(desc), true), style);
                }
            }
        }
        if (old && old != lex)
            old->deleteLater();
        updateStatus();
    }

    // ----------------------------------------------- Document management

    void addEditor(Editor *ed, const QString &title)
    {
        editors.append(ed);
        const int index = tabs->addTab(ed, title);
        tabs->setCurrentIndex(index);
        configureEditor(ed);
        ed->detectEol(ed->text());
    }

    void newDocument()
    {
        ++newCounter;
        auto *ed = new Editor(this);
        ed->setText(QString());
        ed->setModified(false);
        addEditor(ed, QStringLiteral("Neu %1").arg(newCounter));
        refreshTabLabels();
        updateWindowTitle();
        ed->setFocus();
    }

    void openFilesDialog()
    {
        const QString start = settings.value(QStringLiteral("state/lastdir"),
                                             QDir::homePath()).toString();
        const QStringList paths = QFileDialog::getOpenFileNames(
            this, QStringLiteral("Datei(en) öffnen"), start);
        for (const QString &path : paths)
            openFile(path);
        if (!paths.isEmpty())
            settings.setValue(QStringLiteral("state/lastdir"),
                              QFileInfo(paths.first()).absolutePath());
    }

    void openFile(QString path)
    {
        if (path.isEmpty())
            return;
        path = QFileInfo(path).absoluteFilePath();
        for (Editor *ed : editors) {
            if (ed->filepath == path) {          // already open: activate it
                tabs->setCurrentWidget(ed);
                return;
            }
        }

        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) {
            statusBar()->showMessage(
                QStringLiteral("Datei nicht lesbar: %1").arg(path), 5000);
            return;
        }
        QByteArray raw = file.readAll();
        file.close();
        if (raw.startsWith("\xEF\xBB\xBF"))
            raw.remove(0, 3);

        QStringDecoder decoder(QStringConverter::Utf8,
                               QStringConverter::Flag::Stateless);
        QString text = decoder.decode(raw);

        auto *ed = new Editor(this);
        if (decoder.hasError()) {
            text = QString::fromLatin1(raw);
            ed->encoding = QStringLiteral("ansi");
        } else {
            ed->encoding = QStringLiteral("utf-8");
        }
        ed->setText(text);
        ed->setModified(false);
        ed->filepath = path;
        ed->lang = langForPath(path);
        addEditor(ed, ed->baseName());
        refreshTabLabels();
        pushRecent(path);
        updateStatus();
    }

    void saveCurrent()
    {
        Editor *ed = currentEditor();
        if (ed)
            saveEditor(ed);
    }

    void saveCurrentAs()
    {
        Editor *ed = currentEditor();
        if (!ed)
            return;
        const QString suggested = ed->filepath.isEmpty()
            ? settings.value(QStringLiteral("state/lastdir"),
                             QDir::homePath()).toString()
                + QLatin1Char('/') + ed->baseName()
            : ed->filepath;
        const QString path = QFileDialog::getSaveFileName(
            this, QStringLiteral("Speichern unter"), suggested);
        if (path.isEmpty())
            return;
        ed->filepath = QFileInfo(path).absoluteFilePath();
        ed->lang = langForPath(path);
        applyLexer(ed, ed->lang);
        settings.setValue(QStringLiteral("state/lastdir"),
                          QFileInfo(path).absolutePath());
        writeEditor(ed);
    }

    void saveEditor(Editor *ed)
    {
        if (ed->filepath.isEmpty())
            saveCurrentAs();
        else
            writeEditor(ed);
    }

    void saveAll()
    {
        for (Editor *ed : editors)
            if (ed->isModified())
                saveEditor(ed);
    }

    bool writeEditor(Editor *ed)
    {
        const QByteArray data =
            ed->encoding == QStringLiteral("ansi")
                ? ed->text().toLatin1()
                : ed->text().toUtf8();
        QFile file(ed->filepath);
        if (!file.open(QIODevice::WriteOnly)) {
            QMessageBox::critical(this, QStringLiteral("Fehler beim Speichern"),
                                   file.errorString());
            return false;
        }
        file.write(data);
        file.close();
        ed->setModified(false);
        pushRecent(ed->filepath);
        refreshTabLabels();
        updateWindowTitle();
        statusBar()->showMessage(
            QStringLiteral("Gespeichert: %1").arg(ed->filepath), 4000);
        return true;
    }

    bool maybeSave(Editor *ed)
    {
        if (!ed->isModified())
            return true;
        const QMessageBox::StandardButton answer = QMessageBox::question(
            this, QStringLiteral("Ungespeicherte Änderungen"),
            QStringLiteral("Möchten Sie die Änderungen an \"%1\" speichern?")
                .arg(ed->displayTitle()),
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
        if (answer == QMessageBox::Save) {
            saveEditor(ed);
            return !ed->isModified();
        }
        return answer != QMessageBox::Cancel;
    }

    void closeTab(int index)
    {
        if (index < 0)
            return;
        auto *ed = static_cast<Editor *>(tabs->widget(index));
        if (!ed)
            return;
        if (!maybeSave(ed))
            return;
        editors.removeAll(ed);
        tabs->removeTab(index);
        ed->deleteLater();
        if (tabs->count() == 0)
            newDocument();
        else
            onTabChanged();
    }

    void closeAll()
    {
        // closeTab() legt bei 0 Tabs ein neues Dokument an - das wuerde die
        // Schleife endlos laufen lassen. Deshalb hier ohne newDocument.
        while (tabs->count() > 0) {
            auto *ed = static_cast<Editor *>(tabs->widget(tabs->count() - 1));
            if (!ed)
                break;
            if (!maybeSave(ed))
                return;
            editors.removeAll(ed);
            tabs->removeTab(tabs->count() - 1);
            ed->deleteLater();
        }
        newDocument();
        refreshTabLabels();
        updateWindowTitle();
    }

    // ------------------------------------------------------------- Search

    void showFindDialog()
    {
        if (!findDialog)
            findDialog = new FindReplaceDialog(this);
        Editor *ed = currentEditor();
        if (ed && ed->hasSelectedText())
            findDialog->editFind->setText(ed->selectedText());
        findDialog->show();
        findDialog->raise();
        findDialog->activateWindow();
        findDialog->editFind->setFocus();
        findDialog->editFind->selectAll();
    }

    void findStep(bool backward)
    {
        if (!findDialog) {
            showFindDialog();
            return;
        }
        findDialog->findFrom(backward);
    }

    // ------------------------------------------- Highlight / count matches
    // Indicator 8 is reserved for "highlight all matches".
    static constexpr int HL_INDICATOR = 8;

    // Iterate all matches (forward, no wrap). fn(matchStartPos, matchEndPos).
    template <typename Fn>
    void forEachMatch(Editor *ed, const QString &pattern, bool re, bool cs,
                      bool word, Fn fn)
    {
        if (!ed || pattern.isEmpty())
            return;
        // preserve the user's selection/cursor: findFirst moves it
        int sLF = 0, sIF = 0, sLT = 0, sIT = 0;
        const bool hadSel = ed->hasSelectedText();
        if (hadSel)
            ed->getSelection(&sLF, &sIF, &sLT, &sIT);
        else
            ed->getCursorPosition(&sLF, &sIF);
        struct Restore {
            Editor *ed; bool hadSel; int a, b, c, d;
            ~Restore() {
                if (hadSel) ed->setSelection(a, b, c, d);
                else ed->setCursorPosition(a, b);
            }
        } restore{ed, hadSel, sLF, sIF, sLT, sIT};

        int line = 0, index = 0;
        long guard = 0;
        const long maxGuard = ed->text().length() + 10;
        while (guard++ < maxGuard) {
            if (!ed->findFirst(pattern, re, cs, word, false, true, line, index))
                break;
            const long start = ed->SendScintilla(
                QsciScintillaBase::SCI_GETSELECTIONSTART);
            const long end = ed->SendScintilla(
                QsciScintillaBase::SCI_GETSELECTIONEND);
            fn(start, end);
            if (end <= start) {   // empty match: avoid infinite loop
                ++index;
                if (index > ed->text(line).length()) { ++line; index = 0; }
                continue;
            }
            const int l = static_cast<int>(ed->SendScintilla(
                QsciScintillaBase::SCI_LINEFROMPOSITION, end));
            const long lineStart = ed->SendScintilla(
                QsciScintillaBase::SCI_POSITIONFROMLINE, l);
            line = l;
            index = static_cast<int>(end - lineStart);
        }
    }

    void highlightMatches(Editor *ed, const QString &pattern, bool re, bool cs,
                          bool word, bool on)
    {
        if (!ed)
            return;
        ed->SendScintilla(QsciScintillaBase::SCI_SETINDICATORCURRENT,
                          HL_INDICATOR);
        ed->SendScintilla(QsciScintillaBase::SCI_INDICSETSTYLE, HL_INDICATOR,
                          7);  // INDIC_ROUNDBOX
        const QColor accent = themeByKey(themeKey).selBg;
        ed->SendScintilla(QsciScintillaBase::SCI_INDICSETFORE, HL_INDICATOR,
                          accent.rgb() & 0xFFFFFF);
        ed->SendScintilla(QsciScintillaBase::SCI_INDICSETALPHA, HL_INDICATOR, 70);
        const long len = ed->SendScintilla(QsciScintillaBase::SCI_GETLENGTH);
        ed->SendScintilla(QsciScintillaBase::SCI_INDICATORCLEARRANGE, 0, len);
        if (on && !pattern.isEmpty()) {
            forEachMatch(ed, pattern, re, cs, word, [ed](long s, long e){
                ed->SendScintilla(QsciScintillaBase::SCI_INDICATORFILLRANGE,
                                  s, e - s);
            });
        }
    }

    int countMatches(Editor *ed, const QString &pattern, bool re, bool cs,
                     bool word)
    {
        int n = 0;
        forEachMatch(ed, pattern, re, cs, word, [&n](long, long){ ++n; });
        return n;
    }

    void gotoLine()
    {
        Editor *ed = currentEditor();
        if (!ed)
            return;
        int line = 0, index = 0;
        ed->getCursorPosition(&line, &index);
        bool ok = false;
        const int target = QInputDialog::getInt(
            this, QStringLiteral("Gehe zu Zeile"),
            QStringLiteral("Zeilennummer (1 - %1):").arg(ed->lines()),
            line + 1, 1, qMax(1, ed->lines()), 1, &ok);
        if (!ok)
            return;
        ed->setCursorPosition(target - 1, 0);
        ed->ensureLineVisible(target - 1);
    }

    // ---------------------------------------------------- View options

    void zoom(int delta, bool reset = false)
    {
        fontSize = reset ? DefaultFontSize
                         : qBound(MinFontSize, fontSize + delta, MaxFontSize);
        font.setPointSize(fontSize);
        for (Editor *ed : editors) {
            ed->setFont(font);
            if (QsciLexer *lex = ed->lexer())
                lex->setFont(font);
            ed->setMarginWidth(0, ed->fontMetrics().horizontalAdvance(
                                     QStringLiteral("000000")) + 12);
        }
    }

    void setTheme(const QString &key)
    {
        themeKey = key;
        dark = themeByKey(key).dark;
        settings.setValue(QStringLiteral("view/theme"), key);
        const Theme &th = themeByKey(key);
        QApplication::setPalette(paletteFor(th));
        qApp->setStyleSheet(appStyleSheet(th));
        for (Editor *ed : editors)
            applyColors(ed);
        applyDockTheme();
        updateRunVisibility();
        updateStatus();
    }

    static QPalette paletteFor(const Theme &th)
    {
        QPalette pal;
        pal.setColor(QPalette::Window, th.window);
        pal.setColor(QPalette::WindowText, th.windowText);
        pal.setColor(QPalette::Base, th.base);
        pal.setColor(QPalette::Text, th.text);
        pal.setColor(QPalette::Button, th.button);
        pal.setColor(QPalette::ButtonText, th.buttonText);
        pal.setColor(QPalette::Highlight, th.highlight);
        pal.setColor(QPalette::HighlightedText, QColor("#ffffff"));
        pal.setColor(QPalette::ToolTipBase, th.button);
        pal.setColor(QPalette::ToolTipText, th.buttonText);
        return pal;
    }

    // --------------------------------------------- Recently opened

    void pushRecent(const QString &path)
    {
        QStringList recent = settings.value(
            QStringLiteral("recent/files")).toStringList();
        recent.removeAll(path);
        recent.prepend(path);
        while (recent.size() > MaxRecent)
            recent.removeLast();
        settings.setValue(QStringLiteral("recent/files"), recent);
        rebuildRecentMenu();
    }

    void rebuildRecentMenu()
    {
        recentMenu->clear();
        const QStringList recent = settings.value(
            QStringLiteral("recent/files")).toStringList();
        for (const QString &path : recent) {
            QAction *act = recentMenu->addAction(path);
            connect(act, &QAction::triggered, this,
                    [this, path]{ openFile(path); });
        }
        if (recentMenu->isEmpty()) {
            QAction *empty = recentMenu->addAction(QStringLiteral("(leer)"));
            empty->setEnabled(false);
        }
    }

    // -------------------------------------------------- Display updates

    void refreshTabLabels()
    {
        for (Editor *ed : editors) {
            const int index = tabs->indexOf(ed);
            if (index >= 0) {
                tabs->setTabText(index, ed->displayTitle());
                tabs->setTabToolTip(index,
                    ed->filepath.isEmpty()
                        ? QStringLiteral("Unbenanntes Dokument")
                        : ed->filepath);
            }
        }
    }

    void onTabChanged()
    {
        refreshTabLabels();
        updateWindowTitle();
        updateStatus();
        syncMdDock();
        updateRunVisibility();
    }

    void updateWindowTitle()
    {
        Editor *ed = currentEditor();
        if (!ed) {
            setWindowTitle(QStringLiteral("NppLX"));
            setWindowModified(false);
            return;
        }
        setWindowTitle(QStringLiteral("%1[*] - NppLX").arg(ed->baseName()));
        setWindowModified(ed->isModified());
    }

    void updateStatus()
    {
        Editor *ed = currentEditor();
        if (!ed) {
            labelPos->setText(QLatin1String("-"));
            labelLen->setText(QLatin1String("-"));
            labelInfo->setText(QLatin1String("-"));
            return;
        }
        int line = 0, index = 0;
        ed->getCursorPosition(&line, &index);
        labelPos->setText(QStringLiteral("Zeile %1, Spalte %2")
                          .arg(line + 1).arg(index + 1));
        labelLen->setText(QStringLiteral("Länge: %1").arg(ed->text().length()));
        labelInfo->setText(QStringLiteral("%1 | %2 | %3")
            .arg(ed->encoding == QStringLiteral("ansi")
                     ? QStringLiteral("ANSI") : QStringLiteral("UTF-8"),
                 Editor::eolName(ed->eolMode()),
                 ed->lang.isEmpty() ? QStringLiteral("Normaltext")
                                    : ed->lang));
    }

    void cycleTab(int step)
    {
        if (tabs->count() < 2)
            return;
        tabs->setCurrentIndex((tabs->currentIndex() + step + tabs->count())
                              % tabs->count());
    }

    // ---------------------------------------------------------------- Session

    void restoreSession()
    {
        rebuildRecentMenu();
        const QStringList files = settings.value(
            QStringLiteral("session/files")).toStringList();
        for (const QString &path : files) {
            if (QFile::exists(path))
                openFile(path);
        }
        const QStringList args = qApp->arguments();
        for (int i = 1; i < args.size(); ++i) {
            if (QFile::exists(args.at(i)))
                openFile(QFileInfo(args.at(i)).absoluteFilePath());
        }
    }

    void saveSession()
    {
        settings.setValue(QStringLiteral("view/lineno"), flagLineno);
        settings.setValue(QStringLiteral("view/wrap"), flagWrap);
        settings.setValue(QStringLiteral("view/whitespace"), flagWs);
        settings.setValue(QStringLiteral("view/indentguides"), flagGuides);
        settings.setValue(QStringLiteral("view/theme"), themeKey);
        settings.setValue(QStringLiteral("view/fontsize"), fontSize);
        settings.setValue(QStringLiteral("window/geometry"), saveGeometry());
        QStringList open;
        for (Editor *ed : editors)
            if (!ed->filepath.isEmpty())
                open.append(ed->filepath);
        settings.setValue(QStringLiteral("session/files"), open);
    }

protected:
    void closeEvent(QCloseEvent *event) override
    {
        stopRun();   // beendet laufende lokale Prozesse / Docker-Container sauber
        for (Editor *ed : editors) {
            if (!maybeSave(ed)) {
                event->ignore();
                return;
            }
        }
        saveSession();
        event->accept();
    }

    // ------------------------------------------------------- Docks & Markdown

    void buildDocks()
    {
        mdTimer = new QTimer(this);
        mdTimer->setSingleShot(true);
        mdTimer->setInterval(400);
        connect(mdTimer, &QTimer::timeout, this, [this]{ renderMd(); });

        auto *dockBody = new QWidget(this);
        auto *vbox = new QVBoxLayout(dockBody);
        vbox->setContentsMargins(0, 0, 0, 0);
        vbox->setSpacing(0);

        auto *headBar = new QWidget(dockBody);
        auto *hbox = new QHBoxLayout(headBar);
        hbox->setContentsMargins(8, 4, 8, 4);
        hbox->addWidget(new QLabel(QStringLiteral("Markdown-Vorschau"), headBar), 1);
        auto *btnPdf = new QPushButton(QStringLiteral("Als PDF exportieren"), headBar);
        connect(btnPdf, &QPushButton::clicked, this, [this]{ exportPdf(); });
        hbox->addWidget(btnPdf);
        vbox->addWidget(headBar);

        mdView = new QTextBrowser(dockBody);
        mdView->setOpenExternalLinks(true);
        vbox->addWidget(mdView);

        dockMd = new QDockWidget(QStringLiteral("Markdown-Ansicht"), this);
        dockMd->setWidget(dockBody);
        dockMd->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea
                                | Qt::BottomDockWidgetArea);
        dockMd->setFeatures(QDockWidget::DockWidgetClosable
                            | QDockWidget::DockWidgetMovable
                            | QDockWidget::DockWidgetFloatable);
        dockMd->hide();
        addDockWidget(Qt::RightDockWidgetArea, dockMd);
        connect(dockMd, &QDockWidget::visibilityChanged, this, [this](bool on){
            if (actMdDock) {
                const QSignalBlocker guard(actMdDock);
                actMdDock->setChecked(on);
            }
        });

        auto *resBody = new QWidget(this);
        auto *rvbox = new QVBoxLayout(resBody);
        rvbox->setContentsMargins(0, 0, 0, 0);
        rvbox->setSpacing(0);
        resultsHeader = new QLabel(QStringLiteral("Ergebnisse"), resBody);
        resultsHeader->setContentsMargins(8, 4, 8, 4);
        rvbox->addWidget(resultsHeader);
        resultsTree = new QTreeWidget(resBody);
        resultsTree->setColumnCount(2);
        resultsTree->setHeaderLabels({QStringLiteral("Fundstelle"),
                                      QStringLiteral("Text")});
        resultsTree->setRootIsDecorated(true);
        resultsTree->setAlternatingRowColors(true);
        rvbox->addWidget(resultsTree);

        auto jump = [this](QTreeWidgetItem *item) {
            if (!item)
                return;
            const int lineNo = item->data(0, Qt::UserRole + 1).toInt();
            QString path = item->data(0, Qt::UserRole).toString();
            if (item->parent()) {
                const QString parentPath =
                    item->parent()->data(0, Qt::UserRole).toString();
                if (!parentPath.isEmpty())
                    path = parentPath;
            }
            if (!path.isEmpty())
                openFile(path);
            Editor *ed = currentEditor();
            if (ed && lineNo >= 0) {
                const int target = qMin(lineNo, ed->lines() - 1);
                ed->setCursorPosition(target, 0);
                ed->ensureLineVisible(target);
                ed->setFocus();
            }
        };
        connect(resultsTree, &QTreeWidget::itemActivated, this,
                [jump](QTreeWidgetItem *item, int){ jump(item); });
        connect(resultsTree, &QTreeWidget::itemClicked, this,
                [jump](QTreeWidgetItem *item, int){ jump(item); });

        dockResults = new QDockWidget(QStringLiteral("Suchergebnisse"), this);
        dockResults->setWidget(resBody);
        dockResults->setFeatures(QDockWidget::DockWidgetClosable
                                 | QDockWidget::DockWidgetMovable
                                 | QDockWidget::DockWidgetFloatable);
        dockResults->hide();
        addDockWidget(Qt::BottomDockWidgetArea, dockResults);

        // -- Run output dock --------------------------------------------------
        auto *outBody = new QWidget(this);
        auto *ovbox = new QVBoxLayout(outBody);
        ovbox->setContentsMargins(0, 0, 0, 0);
        ovbox->setSpacing(0);
        auto *outHead = new QWidget(outBody);
        auto *ohbox = new QHBoxLayout(outHead);
        ohbox->setContentsMargins(8, 4, 8, 4);
        outHeader = new QLabel(QStringLiteral("Ausgabe"), outHead);
        ohbox->addWidget(outHeader, 1);
        auto *btnClear = new QPushButton(QStringLiteral("Leeren"), outHead);
        connect(btnClear, &QPushButton::clicked, this, [this]{ if (outView) outView->clear(); });
        ohbox->addWidget(btnClear);
        auto *btnStop = new QPushButton(QStringLiteral("Stoppen"), outHead);
        connect(btnStop, &QPushButton::clicked, this, [this]{ stopRun(); });
        ohbox->addWidget(btnStop);
        ovbox->addWidget(outHead);
        outView = new QPlainTextEdit(outBody);
        outView->setReadOnly(true);
        outView->setFont(font);
        outView->setMaximumBlockCount(20000);
        outView->setPlaceholderText(QStringLiteral(
            "Hier erscheint die Ausgabe von ausgefuehrtem Code."));
        ovbox->addWidget(outView);

        dockOut = new QDockWidget(QStringLiteral("Ausgabe"), this);
        dockOut->setWidget(outBody);
        dockOut->setAllowedAreas(Qt::BottomDockWidgetArea | Qt::TopDockWidgetArea);
        dockOut->setFeatures(QDockWidget::DockWidgetClosable
                             | QDockWidget::DockWidgetMovable
                             | QDockWidget::DockWidgetFloatable);
        dockOut->hide();
        addDockWidget(Qt::BottomDockWidgetArea, dockOut);
    }

    // Push the current theme into the dock widgets that render rich text
    // (QTextBrowser viewport ignores app-level background in some Qt builds,
    // so set widget stylesheet + palette explicitly -> text always readable).
    void applyDockTheme()
    {
        if (mdView) {
            const Theme &t = themeByKey(themeKey);
            mdView->setStyleSheet(QStringLiteral(
                "QTextBrowser { background-color: %1; color: %2; border: none; }")
                .arg(t.bg.name(), t.fg.name()));
            // QTextBrowser paints its *viewport*: palette + autoFill there.
            for (QWidget *w : {static_cast<QWidget *>(mdView),
                               mdView->viewport()}) {
                QPalette p = w->palette();
                p.setColor(QPalette::Base, t.bg);
                p.setColor(QPalette::Text, t.fg);
                p.setColor(QPalette::Window, t.bg);
                w->setPalette(p);
                w->setAutoFillBackground(true);
            }
        }
    }

    // Run/Stop toolbar buttons only make sense for executable languages.
    void updateRunVisibility()
    {
        Editor *ed = currentEditor();
        const npplx::LangDef *def = ed ? npplx::findByName(ed->lang) : nullptr;
        const bool runnable = def && def->run != npplx::RunMode::None;
        if (actRun) actRun->setVisible(runnable);
        if (actRunStop) actRunStop->setVisible(runnable);
    }

    void renderMd()
    {
        if (!mdView || !dockMd->isVisible())
            return;
        Editor *ed = currentEditor();
        if (!ed) {
            mdView->clear();
            return;
        }
        mdView->document()->setDefaultStyleSheet(mdPreviewCss(themeByKey(themeKey)));
        if (ed->lang != QLatin1String("Markdown")) {
            mdView->setHtml(QStringLiteral(
                "<p>Die Markdown-Vorschau rendert das aktive Markdown-"
                "Dokument live mit.</p>"
                "<p>Markdown erkennen: Datei mit Endung <code>.md</code> "
                "oeffnen oder Sprache per Ansicht setzen.</p>"));
            return;
        }
        mdView->setHtml(markdownToHtml(ed->text()));
    }

    void syncMdDock()
    {
        if (!dockMd)
            return;
        Editor *ed = currentEditor();
        const bool isMd = ed && ed->lang == QLatin1String("Markdown");
        if (isMd && !dockMd->isVisible()) {
            dockMd->setVisible(true);
            if (actMdDock) {
                const QSignalBlocker guard(actMdDock);
                actMdDock->setChecked(true);
            }
        }
        renderMd();
    }

    // -------------------------------------------------------- PDF & printing

    void exportPdf()
    {
        Editor *ed = currentEditor();
        if (!ed)
            return;
        const QString base = ed->filepath.isEmpty()
                                 ? QStringLiteral("Ausgabe")
                                 : QFileInfo(ed->filepath).completeBaseName();
        const QString start = settings.value(
                                  QStringLiteral("state/lastdir"),
                                  QDir::homePath()).toString()
                              + QLatin1Char('/') + base
                              + QStringLiteral(".pdf");
        const QString out = QFileDialog::getSaveFileName(
            this, QStringLiteral("Als PDF exportieren"), start,
            QStringLiteral("PDF (*.pdf)"));
        if (out.isEmpty())
            return;
        exportEditorToPdf(ed, out);
    }

    void exportEditorToPdf(Editor *ed, const QString &outPath)
    {
        const bool isMd = ed->lang == QLatin1String("Markdown");
        QString html;
        QString css;
        if (isMd) {
            html = markdownToHtml(ed->text());
            css = mdCss();
        } else {
            html = plainTextHtml(ed->text());
            css = QStringLiteral("pre { font-family: monospace; "
                                  "font-size: 10pt; }");
        }
        QString err;
        if (writePdfFromHtml(html, css, outPath, &err))
            statusBar()->showMessage(
                QStringLiteral("PDF exportiert: %1").arg(outPath), 5000);
        else
            QMessageBox::warning(
                this, QStringLiteral("PDF-Export"),
                QStringLiteral("Export fehlgeschlagen: %1").arg(err));
    }

    void printDocument()
    {
        Editor *ed = currentEditor();
        if (!ed)
            return;
        QPrinter printer(QPrinter::HighResolution);
        QPrintDialog dialog(&printer, this);
        if (dialog.exec() != QDialog::Accepted)
            return;
        const bool isMd = ed->lang == QLatin1String("Markdown");
        QTextDocument doc;
        doc.setDefaultStyleSheet(isMd ? mdCss()
            : QStringLiteral("pre { font-family: monospace; "
                             "font-size: 8pt; }"));
        doc.setHtml(isMd ? markdownToHtml(ed->text())
                         : plainTextHtml(ed->text()));
        doc.setPageSize(printer.pageLayout()
                            .paintRectPixels(printer.resolution()).size());
        doc.print(&printer);
    }

    // ------------------------------------------ Find all & find in files

    QRegularExpression buildSearchPattern(const QString &text,
                                          bool caseSensitive)
    {
        return QRegularExpression(QRegularExpression::escape(text),
            caseSensitive ? QRegularExpression::NoPatternOption
                          : QRegularExpression::CaseInsensitiveOption);
    }

    void findAllInDocument()
    {
        Editor *ed = currentEditor();
        if (!ed)
            return;
        if (!findDialog)
            showFindDialog();
        const QString needle = findDialog ? findDialog->editFind->text()
                                           : QString();
        if (needle.isEmpty()) {
            statusBar()->showMessage(
                QStringLiteral("Kein Suchbegriff eingegeben."), 4000);
            return;
        }

        resultsTree->clear();
        auto *rootItem = new QTreeWidgetItem(resultsTree);
        rootItem->setText(0, QStringLiteral("Dokument"));
        rootItem->setToolTip(0, ed->filepath.isEmpty()
                                    ? QStringLiteral("Unbenannt")
                                    : ed->filepath);
        rootItem->setData(0, Qt::UserRole, QString());
        rootItem->setData(0, Qt::UserRole + 1, -1);

        const QRegularExpression re = buildSearchPattern(
            needle, findDialog->checkCase->isChecked());
        int matches = 0;
        for (int line = 0; line < ed->lines() && matches < 1000; ++line) {
            const QString text = ed->text(line);
            QRegularExpressionMatchIterator it = re.globalMatch(text);
            while (it.hasNext() && matches < 1000) {
                const QRegularExpressionMatch m = it.next();
                auto *item = new QTreeWidgetItem(rootItem);
                item->setText(0, QStringLiteral("Zeile %1, Spalte %2")
                                  .arg(line + 1).arg(m.capturedStart() + 1));
                item->setText(1, text.trimmed());
                item->setData(0, Qt::UserRole, QString());
                item->setData(0, Qt::UserRole + 1, line);
                ++matches;
            }
        }
        rootItem->setExpanded(true);
        if (dockResults->isHidden())
            dockResults->show();
        resultsHeader->setText(
            QStringLiteral("Alle suchen: %1 Treffer im Dokument").arg(matches));
        statusBar()->showMessage(
            QStringLiteral("%1 Treffer im Dokument.").arg(matches), 5000);
    }

    void findInFiles()
    {
        QDialog dialog(this);
        dialog.setWindowTitle(QStringLiteral("In Dateien suchen"));
        dialog.setModal(true);
        dialog.setMinimumWidth(540);
        auto *grid = new QGridLayout(&dialog);

        auto *editPattern = new QLineEdit(&dialog);
        editPattern->setPlaceholderText(QStringLiteral("Suchen nach"));
        if (findDialog && !findDialog->editFind->text().isEmpty())
            editPattern->setText(findDialog->editFind->text());
        else if (Editor *ed = currentEditor(); ed && ed->hasSelectedText())
            editPattern->setText(ed->selectedText());

        auto *editDir = new QLineEdit(&dialog);
        editDir->setText(settings.value(QStringLiteral("state/lastdir"),
                                        QDir::homePath()).toString());
        auto *btnBrowse = new QPushButton(QStringLiteral("Durchsuchen ..."),
                                           &dialog);
        connect(btnBrowse, &QPushButton::clicked, this, [&dialog, editDir]{
            const QString dir = QFileDialog::getExistingDirectory(
                &dialog, QStringLiteral("Ordner waehlen"), editDir->text());
            if (!dir.isEmpty())
                editDir->setText(dir);
        });

        auto *editFilter = new QLineEdit(&dialog);
        editFilter->setText(QStringLiteral("*"));
        editFilter->setPlaceholderText(QStringLiteral("z. B. *.md, *.txt"));

        auto *checkCase = new QCheckBox(
            QStringLiteral("Gross-/Kleinschreibung beachten"), &dialog);
        auto *checkSub = new QCheckBox(
            QStringLiteral("Unterverzeichnisse durchsuchen"), &dialog);
        checkSub->setChecked(true);

        auto *buttons = new QDialogButtonBox(
            QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
        connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

        grid->addWidget(new QLabel(QStringLiteral("Suchen nach:"), &dialog), 0, 0);
        grid->addWidget(editPattern, 0, 1, 1, 2);
        grid->addWidget(new QLabel(QStringLiteral("Ordner:"), &dialog), 1, 0);
        grid->addWidget(editDir, 1, 1);
        grid->addWidget(btnBrowse, 1, 2);
        grid->addWidget(new QLabel(QStringLiteral("Dateifilter:"), &dialog), 2, 0);
        grid->addWidget(editFilter, 2, 1, 1, 2);
        grid->addWidget(checkCase, 3, 0, 1, 3);
        grid->addWidget(checkSub, 4, 0, 1, 3);
        grid->addWidget(buttons, 5, 0, 1, 3);

        if (dialog.exec() != QDialog::Accepted)
            return;
        runFindInFiles(editPattern->text(), editDir->text(),
                       editFilter->text(), checkCase->isChecked(),
                       checkSub->isChecked());
    }

    void runFindInFiles(const QString &needle, const QString &folder,
                        const QString &filter, bool caseSensitive,
                        bool recursive)
    {
        if (needle.isEmpty() || folder.isEmpty() || !QFile::exists(folder)) {
            statusBar()->showMessage(
                QStringLiteral("In Dateien suchen: ungueltige Eingabe."), 5000);
            return;
        }
        settings.setValue(QStringLiteral("state/lastdir"), folder);

        const QRegularExpression re = buildSearchPattern(needle, caseSensitive);
        QStringList nameFilters;
        for (const QString &f
             : filter.split(QLatin1Char(','), Qt::SkipEmptyParts)) {
            const QString t = f.trimmed();
            if (!t.isEmpty())
                nameFilters.append(t);
        }
        if (nameFilters.isEmpty())
            nameFilters.append(QStringLiteral("*"));

        resultsTree->clear();
        int matchCount = 0;
        int fileCount = 0;

        QDirIterator it(folder, nameFilters, QDir::Files,
                       recursive ? QDirIterator::Subdirectories
                                 : QDirIterator::NoIteratorFlags);
        while (it.hasNext() && matchCount < 500) {
            const QString path = it.next();
            const QFileInfo info(path);
            if (info.size() > 8LL * 1024 * 1024)
                continue; // skip large files
            const QString content = readTextFileBest(path);
            if (content.contains(QLatin1Char('\0')))
                continue; // skip binary files

            QTreeWidgetItem *itemForFile = nullptr;
            const QStringList fileLines = content.split(QLatin1Char('\n'));
            for (int line = 0;
                 line < fileLines.size() && matchCount < 500; ++line) {
                auto mt = re.globalMatch(fileLines.at(line));
                while (mt.hasNext() && matchCount < 500) {
                    mt.next();
                    if (!itemForFile) {
                        itemForFile = new QTreeWidgetItem(resultsTree);
                        itemForFile->setText(0, info.fileName());
                        itemForFile->setToolTip(0, path);
                        itemForFile->setText(1, info.dir().path());
                        itemForFile->setData(0, Qt::UserRole, path);
                        itemForFile->setData(0, Qt::UserRole + 1, -1);
                        ++fileCount;
                    }
                    auto *hit = new QTreeWidgetItem(itemForFile);
                    hit->setText(0, QStringLiteral("Zeile %1").arg(line + 1));
                    hit->setText(1, fileLines.at(line).trimmed());
                    hit->setData(0, Qt::UserRole, path);
                    hit->setData(0, Qt::UserRole + 1, line);
                    ++matchCount;
                }
            }
        }

        if (dockResults->isHidden())
            dockResults->show();
        resultsHeader->setText(
            QStringLiteral("In Dateien suchen: %1 Treffer in %2 Dateien")
                .arg(matchCount).arg(fileCount));
        statusBar()->showMessage(
            QStringLiteral("%1 Treffer in %2 Dateien.")
                .arg(matchCount).arg(fileCount), 5000);
    }

    // ---------------------------------------------------- Line operations

    void selectWholeLines(Editor *ed)
    {
        if (!ed || !ed->hasSelectedText())
            return;
        int lineFrom = 0, indexFrom = 0, lineTo = 0, indexTo = 0;
        ed->getSelection(&lineFrom, &indexFrom, &lineTo, &indexTo);
        QString last = ed->text(lineTo);
        while (!last.isEmpty() && (last.endsWith(QLatin1Char('\n'))
                                   || last.endsWith(QLatin1Char('\r'))))
            last.chop(1);
        ed->setSelection(lineFrom, 0, lineTo, last.length());
    }

    void duplicateLine()
    {
        Editor *ed = currentEditor();
        if (!ed)
            return;
        int lineFrom = 0, indexFrom = 0, lineTo = 0, indexTo = 0;
        bool block = false;
        if (ed->hasSelectedText()) {
            ed->getSelection(&lineFrom, &indexFrom, &lineTo, &indexTo);
            block = (lineTo > lineFrom);
        }
        if (block) {
            const QString eol = eolString(ed);
            QStringList blockLines;
            for (int l = lineFrom; l <= lineTo; ++l) {
                QString t = ed->text(l);
                while (!t.isEmpty() && (t.endsWith(QLatin1Char('\n'))
                                       || t.endsWith(QLatin1Char('\r'))))
                    t.chop(1);
                blockLines.append(t);
            }
            ed->beginUndoAction();
            ed->insertAt(blockLines.join(eol) + eol, lineTo + 1, 0);
            ed->endUndoAction();
            return;
        }
        ed->SendScintilla(QsciScintillaBase::SCI_LINEDUPLICATE);
    }

    void deleteLine()
    {
        Editor *ed = currentEditor();
        if (!ed)
            return;
        int lineFrom = 0, indexFrom = 0, lineTo = 0, indexTo = 0;
        if (ed->hasSelectedText()) {
            ed->getSelection(&lineFrom, &indexFrom, &lineTo, &indexTo);
            if (lineTo > lineFrom) {
                QString lastRaw = ed->text(lineTo);
                while (!lastRaw.isEmpty() && (lastRaw.endsWith(QLatin1Char('\n'))
                                              || lastRaw.endsWith(QLatin1Char('\r'))))
                    lastRaw.chop(1);
                const int lastLineIndex = ed->lines() - 1;
                ed->beginUndoAction();
                if (lineTo < lastLineIndex) {
                    // including the line ending of the last block line
                    ed->setSelection(lineFrom, 0, lineTo + 1, 0);
                } else if (lineFrom > 0) {
                    // block ends at end of file: remove the preceding EOL
                    QString prev = ed->text(lineFrom - 1);
                    while (!prev.isEmpty() && (prev.endsWith(QLatin1Char('\n'))
                                               || prev.endsWith(QLatin1Char('\r'))))
                        prev.chop(1);
                    ed->setSelection(lineFrom - 1, prev.length(),
                                     lineTo, lastRaw.length());
                } else {
                    // entire document selected
                    ed->setSelection(lineFrom, 0, lineTo, lastRaw.length());
                }
                ed->replaceSelectedText(QString());
                ed->endUndoAction();
                return;
            }
        }
        ed->SendScintilla(QsciScintillaBase::SCI_LINEDELETE);
    }

    void moveLineUp()
    {
        if (Editor *ed = currentEditor())
            ed->SendScintilla(QsciScintillaBase::SCI_MOVESELECTEDLINESUP);
    }

    void moveLineDown()
    {
        if (Editor *ed = currentEditor())
            ed->SendScintilla(QsciScintillaBase::SCI_MOVESELECTEDLINESDOWN);
    }

    void indentSelection()
    {
        if (Editor *ed = currentEditor())
            ed->SendScintilla(QsciScintillaBase::SCI_TAB);
    }

    void outdentSelection()
    {
        if (Editor *ed = currentEditor())
            ed->SendScintilla(QsciScintillaBase::SCI_BACKTAB);
    }

    QString eolString(Editor *ed) const
    {
        switch (ed->eolMode()) {
        case QsciScintilla::EolWindows: return QStringLiteral("\r\n");
        case QsciScintilla::EolMac:    return QStringLiteral("\r");
        default:                        return QStringLiteral("\n");
        }
    }

    void transformSelectedLines(
        const std::function<QStringList(const QStringList &)> &transform)
    {
        Editor *ed = currentEditor();
        if (!ed)
            return;
        int lineFrom = 0, indexFrom = 0, lineTo = 0, indexTo = 0;
        if (ed->hasSelectedText()) {
            ed->getSelection(&lineFrom, &indexFrom, &lineTo, &indexTo);
        } else {
            lineTo = ed->lines() - 1;
        }
        if (lineTo < lineFrom)
            return;

        QStringList linesList;
        auto stripEol = [](QString t) {
            while (!t.isEmpty() && (t.endsWith(QLatin1Char('\n'))
                                   || t.endsWith(QLatin1Char('\r'))))
                t.chop(1);
            return t;
        };
        for (int l = lineFrom; l <= lineTo; ++l)
            linesList.append(stripEol(ed->text(l)));
        linesList = transform(linesList);
        if (linesList.isEmpty())
            linesList.append(QString());

        ed->beginUndoAction();
        ed->setSelection(lineFrom, 0, lineTo, stripEol(ed->text(lineTo)).length());
        ed->replaceSelectedText(linesList.join(eolString(ed)));
        ed->setSelection(lineFrom, 0, lineTo, linesList.last().length());
        ed->endUndoAction();
    }

    void sortLinesAsc()
    {
        transformSelectedLines([](QStringList ls) {
            std::sort(ls.begin(), ls.end(),
                      [](const QString &a, const QString &b) {
                          return a.compare(b, Qt::CaseInsensitive) < 0;
                      });
            return ls;
        });
    }

    void sortLinesDesc()
    {
        transformSelectedLines([](QStringList ls) {
            std::sort(ls.begin(), ls.end(),
                      [](const QString &a, const QString &b) {
                          return a.compare(b, Qt::CaseInsensitive) > 0;
                      });
            return ls;
        });
    }

    void uniqueLines()
    {
        transformSelectedLines([](QStringList ls) {
            std::sort(ls.begin(), ls.end());
            ls.erase(std::unique(ls.begin(), ls.end()), ls.end());
            return ls;
        });
    }

    void trimTrailing()
    {
        transformSelectedLines([](QStringList ls) {
            for (QString &ln : ls) {
                while (!ln.isEmpty()
                       && (ln.endsWith(QLatin1Char(' '))
                           || ln.endsWith(QLatin1Char('\t')))) {
                    ln.chop(1);
                }
            }
            return ls;
        });
    }

    void trimBoth()
    {
        transformSelectedLines([](QStringList ls) {
            for (QString &ln : ls)
                ln = ln.trimmed();
            return ls;
        });
    }

    // --------------------------------------------- Upper/lower case

    static QString titleCaseText(const QString &s)
    {
        QString r(s);
        bool atWordStart = true;
        for (QChar &ch : r) {
            if (ch.isLetter()) {
                ch = atWordStart ? ch.toUpper() : ch.toLower();
                atWordStart = false;
            } else if (ch.isSpace()) {
                atWordStart = true;
            }
        }
        return r;
    }

    void convertCase(int mode) // 0 = UPPER, 1 = lower, 2 = Title Case
    {
        Editor *ed = currentEditor();
        if (!ed)
            return;
        if (ed->hasSelectedText()) {
            const QString sel = ed->selectedText();
            ed->beginUndoAction();
            ed->replaceSelectedText(mode == 0 ? sel.toUpper()
                                : mode == 1 ? sel.toLower()
                                            : titleCaseText(sel));
            ed->endUndoAction();
            return;
        }
        int line = 0, index = 0;
        ed->getCursorPosition(&line, &index);
        const QString lineText = ed->text(line);
        int from = index, to = index;
        while (from > 0 && lineText.at(from - 1).isLetterOrNumber())
            --from;
        while (to < lineText.size() && lineText.at(to).isLetterOrNumber())
            ++to;
        if (from == to)
            return;
        const QString word = lineText.mid(from, to - from);
        const QString conv = mode == 0 ? word.toUpper()
                              : mode == 1 ? word.toLower()
                                          : titleCaseText(word);
        ed->beginUndoAction();
        ed->setSelection(line, from, line, to);
        ed->replaceSelectedText(conv);
        ed->endUndoAction();
    }

    void upperCase() { convertCase(0); }
    void lowerCase() { convertCase(1); }
    void titleCase() { convertCase(2); }

    // ---------------------------------------------------- Line comment

    static QString commentTokenFor(const QString &lang)
    {
        return npplx::commentToken(lang);
    }

    void toggleLineComment()
    {
        Editor *ed = currentEditor();
        if (!ed)
            return;
        const QString token = commentTokenFor(ed->lang);
        if (token.isEmpty()) {
            statusBar()->showMessage(
                QStringLiteral("Fuer diese Sprache ist kein "
                               "Zeilenkommentar definiert."), 4000);
            return;
        }

        int lineFrom = 0, indexFrom = 0, lineTo = 0, indexTo = 0;
        if (ed->hasSelectedText()) {
            ed->getSelection(&lineFrom, &indexFrom, &lineTo, &indexTo);
        } else {
            ed->getCursorPosition(&lineFrom, &indexFrom);
            lineTo = lineFrom;
        }

        bool allCommented = true;
        for (int l = lineFrom; l <= lineTo; ++l) {
            QString lnR = ed->text(l);
            while (!lnR.isEmpty() && (lnR.endsWith(QLatin1Char('\n'))
                                      || lnR.endsWith(QLatin1Char('\r'))))
                lnR.chop(1);
            const QString ln = lnR.trimmed();
            if (!ln.isEmpty() && !ln.startsWith(token)) {
                allCommented = false;
                break;
            }
        }

        QStringList result;
        for (int l = lineFrom; l <= lineTo; ++l) {
            QString ln = ed->text(l);
            while (!ln.isEmpty() && (ln.endsWith(QLatin1Char('\n'))
                                    || ln.endsWith(QLatin1Char('\r'))))
                ln.chop(1);
            if (allCommented) {
                const int idx = ln.indexOf(token);
                if (idx >= 0) {
                    ln.remove(idx, token.size());
                    if (ln.size() > idx && ln.at(idx) == QLatin1Char(' '))
                        ln.remove(idx, 1);
                }
            } else {
                int lead = 0;
                while (lead < ln.size() && ln.at(lead).isSpace())
                    ++lead;
                if (lead == ln.size())
                    { result.append(ln); continue; } // empty line untouched
                ln.insert(lead, token + QLatin1Char(' '));
            }
            result.append(ln);
        }

        QString lastLine = ed->text(lineTo);
        while (!lastLine.isEmpty() && (lastLine.endsWith(QLatin1Char('\n'))
                                      || lastLine.endsWith(QLatin1Char('\r'))))
            lastLine.chop(1);
        ed->beginUndoAction();
        ed->setSelection(lineFrom, 0, lineTo, lastLine.length());
        ed->replaceSelectedText(result.join(eolString(ed)));
        ed->setSelection(lineFrom, 0, lineTo, result.last().length());
        ed->endUndoAction();
    }

    // -------------------------------------------------------------- Bookmarks

    void toggleBookmarkAt(Editor *ed, int line)
    {
        if (!ed || ed->bmMarker < 0)
            return;
        if (ed->markersAtLine(line) & (1u << ed->bmMarker))
            ed->markerDelete(line, ed->bmMarker);
        else
            ed->markerAdd(line, ed->bmMarker);
    }

    void toggleBookmarkCurrent()
    {
        Editor *ed = currentEditor();
        if (!ed)
            return;
        int line = 0, index = 0;
        ed->getCursorPosition(&line, &index);
        toggleBookmarkAt(ed, line);
    }

    void gotoBookmark(bool forward)
    {
        Editor *ed = currentEditor();
        if (!ed || ed->bmMarker < 0)
            return;
        int line = 0, index = 0;
        ed->getCursorPosition(&line, &index);
        const int mask = 1 << ed->bmMarker;
        int target = -1;
        if (forward) {
            target = ed->markerFindNext(line + 1, mask);
            if (target < 0)
                target = ed->markerFindNext(0, mask);
        } else {
            target = ed->markerFindPrevious(line - 1, mask);
            if (target < 0)
                target = ed->markerFindPrevious(ed->lines() - 1, mask);
        }
        if (target < 0)
            return;
        ed->setCursorPosition(target, 0);
        ed->ensureLineVisible(target);
    }

    void clearBookmarks()
    {
        Editor *ed = currentEditor();
        if (ed && ed->bmMarker >= 0)
            ed->markerDeleteAll(ed->bmMarker);
    }

    // ------------------------------------------------- Document statistics

    void documentStats()
    {
        Editor *ed = currentEditor();
        if (!ed)
            return;
        const QString text = ed->text();
        static const QRegularExpression wordRe(QStringLiteral("\\S+"));
        int words = 0;
        auto wt = wordRe.globalMatch(text);
        while (wt.hasNext()) { wt.next(); ++words; }

        QString selInfo;
        if (ed->hasSelectedText()) {
            const QString sel = ed->selectedText();
            int selWords = 0;
            auto st = wordRe.globalMatch(sel);
            while (st.hasNext()) { st.next(); ++selWords; }
            selInfo = QStringLiteral("<p>Auswahl: %1 Zeichen, %2 Woerter</p>")
                          .arg(sel.size()).arg(selWords);
        }

        QMessageBox::information(
            this, QStringLiteral("Dokumentstatistik"),
            QStringLiteral("<p>Zeilen: %1</p><p>Woerter: %2</p>"
                           "<p>Zeichen: %3</p>%4")
                .arg(ed->lines()).arg(words).arg(text.size()).arg(selInfo));
    }

private:
    QAction *mkAction(const QString &text,
                      const QKeySequence &shortcut = QKeySequence())
    {
        auto *act = new QAction(text, this);
        act->setShortcut(shortcut);
        return act;
    }

    // ------------------------------------------------------------- Run code

    void appendOutput(const QString &text, const QColor &color = QColor())
    {
        if (!outView)
            return;
        QTextCharFormat fmt;
        if (color.isValid())
            fmt.setForeground(color);
        QTextCursor c = outView->textCursor();
        c.movePosition(QTextCursor::End);
        c.setCharFormat(fmt);
        c.insertText(text);
        outView->setTextCursor(c);
        outView->ensureCursorVisible();
    }

    void setRunUi(bool running)
    {
        if (actRun) actRun->setEnabled(runEnabled && !running);
        if (actRunStop) actRunStop->setEnabled(running);
    }

    // Quote a string for safe use inside a POSIX shell command
    // (single quotes; embedded single quotes become '"'"').
    static QString shQuote(const QString &s)
    {
        QString r(s);
        r.replace(QLatin1Char('\''), QStringLiteral("'\"'\"'"));
        return QLatin1Char('\'') + r + QLatin1Char('\'');
    }

    // Build the inner shell command that runs/compiles the given file.
    // All paths are shQuote()d - never interpolate raw file names.
    // In container mode the file lives under /work, locally at its real path.
    QString buildInnerCommand(const npplx::LangDef &def, const QString &file,
                              const QString &workDir, bool inContainer)
    {
        const QString f = shQuote(inContainer
            ? QStringLiteral("/work/") + QFileInfo(file).fileName()
            : file);
        const QString cmd = QLatin1String(def.runCmd);
        switch (def.run) {
        case npplx::RunMode::Direct:
        case npplx::RunMode::Shell:
            return QStringLiteral("%1 %2").arg(cmd, f);
        case npplx::RunMode::C:
            return QStringLiteral("gcc -O2 %1 -o %2/a.out && %2/a.out")
                .arg(f, shQuote(workDir));
        case npplx::RunMode::Cpp:
            return QStringLiteral("g++ -O2 -std=c++17 %1 -o %2/a.out && %2/a.out")
                .arg(f, shQuote(workDir));
        case npplx::RunMode::Java: {
            const QString cls = QFileInfo(file).completeBaseName();
            const QString dir = inContainer ? QStringLiteral("/work")
                                            : shQuote(workDir);
            return QStringLiteral("javac %1 && java -cp %2 %3").arg(f, dir, cls);
        }
        default:
            return QString();
        }
    }

    void runCurrent()
    {
        if (!runEnabled) {
            statusBar()->showMessage(QStringLiteral(
                "Code-Ausfuehrung ist deaktiviert. Bitte unter "
                "'Ausfuehren -> Code-Ausfuehrung erlauben' einschalten."), 6000);
            return;
        }
        Editor *ed = currentEditor();
        if (!ed)
            return;
        const npplx::LangDef *def = npplx::findByName(ed->lang);
        if (!def || def->run == npplx::RunMode::None) {
            statusBar()->showMessage(QStringLiteral(
                "Fuer diese Sprache ist keine Ausfuehrung definiert."), 5000);
            return;
        }
        if (runProc && runProc->state() != QProcess::NotRunning)
            return;

        // Use the real file when possible; otherwise spill the buffer to a
        // temp file (also when the document has unsaved changes). The temp
        // dir comes from QTemporaryDir: atomically created with 0700, so no
        // predictable /tmp path and no symlink race.
        QString file = ed->filepath;
        QString workDir = QFileInfo(file).absolutePath();
        if (file.isEmpty() || ed->isModified()) {
            if (!runTempDir) {
                runTempDir = new QTemporaryDir(
                    QDir::temp().filePath(QStringLiteral("npplx-run-XXXXXX")));
                runTempDir->setAutoRemove(true);
                if (!runTempDir->isValid()) {
                    statusBar()->showMessage(QStringLiteral(
                        "Temporäres Verzeichnis konnte nicht angelegt werden."),
                        5000);
                    return;
                }
            }
            workDir = runTempDir->path();
            const QString base = file.isEmpty()
                ? QStringLiteral("untitled") : QFileInfo(file).fileName();
            file = workDir + QLatin1Char('/') + base;
            QFile f(file);
            if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                f.write(ed->text().toUtf8());
                f.close();
            } else {
                statusBar()->showMessage(QStringLiteral(
                    "Temporäre Datei nicht schreibbar."), 5000);
                return;
            }
        }

        const bool inContainer = runContainer;
        if (inContainer
            && QStandardPaths::findExecutable(QStringLiteral("docker")).isEmpty()) {
            statusBar()->showMessage(QStringLiteral(
                "Docker nicht gefunden - lokale Ausfuehrung wird verwendet."), 5000);
        }
        const bool useContainer = inContainer
            && !QStandardPaths::findExecutable(QStringLiteral("docker")).isEmpty();

        QString program;
        QStringList args;
        if (useContainer) {
            // Hardened container: no network, resource limits, non-root user,
            // only the file's directory mounted. Arguments are passed as a
            // list (no host shell), the inner command uses shQuote()d paths.
            const QString inner = buildInnerCommand(*def, file,
                                                    QStringLiteral("/tmp"), true);
            program = QStringLiteral("docker");
            args = {QStringLiteral("run"), QStringLiteral("--rm"), QStringLiteral("-i"),
                    QStringLiteral("--network"), QStringLiteral("none"),
                    QStringLiteral("--user"),
                    QStringLiteral("%1:%2").arg(::getuid()).arg(::getgid()),
                    QStringLiteral("--memory"), QStringLiteral("512m"),
                    QStringLiteral("--cpus"), QStringLiteral("1"),
                    QStringLiteral("-v"), QStringLiteral("%1:/work").arg(workDir),
                    QStringLiteral("-w"), QStringLiteral("/work"),
                    QLatin1String(def->image),
                    QStringLiteral("sh"), QStringLiteral("-c"), inner};
        } else if (def->run == npplx::RunMode::Direct
                   || def->run == npplx::RunMode::Shell) {
            // No shell at all: interpreter + file as separate arguments,
            // so file names with spaces/quotes/metacharacters are safe.
            QStringList parts = QProcess::splitCommand(
                QString::fromLatin1(def->runCmd));
            if (parts.isEmpty()) {
                statusBar()->showMessage(QStringLiteral(
                    "Kein Interpreter konfiguriert."), 5000);
                return;
            }
            program = parts.takeFirst();
            args = parts;
            args.append(file);
        } else {
            // Compiled languages need a shell for "compile && run", but all
            // interpolated paths are shQuote()d.
            const QString inner = buildInnerCommand(*def, file, workDir, false);
            program = QStringLiteral("/bin/sh");
            args = {QStringLiteral("-c"), inner};
        }

        if (!dockOut->isVisible())
            dockOut->setVisible(true);
        outView->clear();
        appendOutput(QStringLiteral("$ %1 %2\n\n").arg(program, args.join(QLatin1Char(' '))),
                     themeByKey(themeKey).dark ? QColor("#9cdcfe") : QColor("#0000aa"));
        if (outHeader)
            outHeader->setText(QStringLiteral("Ausgabe: %1 (%2)")
                .arg(QLatin1String(def->name),
                     useContainer ? QStringLiteral("Docker-Container")
                                  : QStringLiteral("lokal")));

        if (!runProc) {
            runProc = new QProcess(this);
            connect(runProc, &QProcess::readyReadStandardOutput, this, [this]{
                appendOutput(QString::fromUtf8(runProc->readAllStandardOutput()));
            });
            connect(runProc, &QProcess::readyReadStandardError, this, [this]{
                appendOutput(QString::fromUtf8(runProc->readAllStandardError()),
                             QColor("#f14c4c"));
            });
            connect(runProc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
                    this, [this](int code, QProcess::ExitStatus){
                appendOutput(QStringLiteral("\n[ Prozess beendet, Exit-Code %1 ]\n")
                             .arg(code),
                             QColor("#6a9955"));
                setRunUi(false);
            });
            connect(runProc, &QProcess::errorOccurred, this, [this](QProcess::ProcessError){
                appendOutput(QStringLiteral("\n[ Fehler: %1 ]\n")
                             .arg(runProc->errorString()), QColor("#f14c4c"));
                setRunUi(false);
            });
        }
        runProc->setWorkingDirectory(workDir);
        runProc->start(program, args);
        setRunUi(true);
        statusBar()->showMessage(QStringLiteral("Ausfuehren: %1").arg(file), 5000);
    }

    void stopRun()
    {
        if (runProc && runProc->state() != QProcess::NotRunning) {
            runProc->kill();
            appendOutput(QStringLiteral("\n[ abgebrochen ]\n"), QColor("#f14c4c"));
            setRunUi(false);
        }
    }

    void buildMenus()
    {
        QMenuBar *bar = menuBar();

        // -- File ---------------------------------------------------------------
        QMenu *menuFile = bar->addMenu(QStringLiteral("Datei"));

        QAction *actNew = mkAction(QStringLiteral("Neu"), QKeySequence::New);
        connect(actNew, &QAction::triggered, this, [this]{ newDocument(); });
        actNew->setIcon(style()->standardIcon(QStyle::SP_FileIcon));

        QAction *actOpen = mkAction(QStringLiteral("Öffnen ..."), QKeySequence::Open);
        connect(actOpen, &QAction::triggered, this, [this]{ openFilesDialog(); });
        actOpen->setIcon(style()->standardIcon(QStyle::SP_DirOpenIcon));

        recentMenu = menuFile->addMenu(QStringLiteral("Zuletzt geöffnet"));

        QAction *actSave = mkAction(QStringLiteral("Speichern"), QKeySequence::Save);
        connect(actSave, &QAction::triggered, this, [this]{ saveCurrent(); });
        actSave->setIcon(style()->standardIcon(QStyle::SP_DialogSaveButton));

        QAction *actSaveAs = mkAction(QStringLiteral("Speichern unter ..."),
                                      QKeySequence(QStringLiteral("Ctrl+Shift+S")));
        connect(actSaveAs, &QAction::triggered, this, [this]{ saveCurrentAs(); });

        QAction *actSaveAll = mkAction(QStringLiteral("Alle speichern"),
                                       QKeySequence(QStringLiteral("Ctrl+Alt+S")));
        connect(actSaveAll, &QAction::triggered, this, [this]{ saveAll(); });

        QAction *actExportPdf =
            mkAction(QStringLiteral("Als PDF exportieren ..."));
        connect(actExportPdf, &QAction::triggered, this, [this]{ exportPdf(); });
        actExportPdf->setIcon(style()->standardIcon(QStyle::SP_DialogSaveButton));

        QAction *actPrint = mkAction(QStringLiteral("Drucken ..."),
                                     QKeySequence::Print);
        connect(actPrint, &QAction::triggered, this, [this]{ printDocument(); });

        QAction *actClose = mkAction(QStringLiteral("Schließen"),
                                      QKeySequence(QStringLiteral("Ctrl+W")));
        connect(actClose, &QAction::triggered, this,
                [this]{ closeTab(tabs->currentIndex()); });

        QAction *actCloseAll = mkAction(QStringLiteral("Alle schließen"),
                                        QKeySequence(QStringLiteral("Ctrl+Shift+W")));
        connect(actCloseAll, &QAction::triggered, this, [this]{ closeAll(); });

        QAction *actQuit = mkAction(QStringLiteral("Beenden"),
                                     QKeySequence(QStringLiteral("Ctrl+Shift+Q")));
        connect(actQuit, &QAction::triggered, this, [this]{ close(); });

        menuFile->addAction(actNew);
        menuFile->addAction(actOpen);
        menuFile->addAction(recentMenu->menuAction());
        menuFile->addSeparator();
        menuFile->addAction(actSave);
        menuFile->addAction(actSaveAs);
        menuFile->addAction(actSaveAll);
        menuFile->addAction(actExportPdf);
        menuFile->addAction(actPrint);
        menuFile->addSeparator();
        menuFile->addAction(actClose);
        menuFile->addAction(actCloseAll);
        menuFile->addSeparator();
        QAction *actCloseOthers = menuFile->addAction(
            QStringLiteral("Alle anderen Tabs schliessen"));
        connect(actCloseOthers, &QAction::triggered, this, [this]{
            Editor *cur = currentEditor();
            for (int i = tabs->count() - 1; i >= 0; --i) {
                if (tabs->widget(i) != cur)
                    closeTab(i);
            }
        });
        QAction *actReadOnly = menuFile->addAction(
            QStringLiteral("Nur lesen umschalten"));
        actReadOnly->setCheckable(true);
        actReadOnly->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+R")));
        connect(actReadOnly, &QAction::toggled, this, [this](bool on){
            if (Editor *ed = currentEditor())
                ed->setReadOnly(on);
        });
        QAction *actOpenFolder = menuFile->addAction(
            QStringLiteral("Enthaltenden Ordner oeffnen"));
        connect(actOpenFolder, &QAction::triggered, this, [this]{
            if (Editor *ed = currentEditor(); !ed->filepath.isEmpty())
                QDesktopServices::openUrl(QUrl::fromLocalFile(
                    QFileInfo(ed->filepath).absolutePath()));
        });
        QAction *actCopyPath = menuFile->addAction(
            QStringLiteral("Dateipfad kopieren"));
        connect(actCopyPath, &QAction::triggered, this, [this]{
            if (Editor *ed = currentEditor(); !ed->filepath.isEmpty()) {
                QApplication::clipboard()->setText(ed->filepath);
                statusBar()->showMessage(QStringLiteral("Pfad kopiert."), 3000);
            }
        });
        menuFile->addAction(actCloseOthers);
        menuFile->addAction(actReadOnly);
        menuFile->addAction(actOpenFolder);
        menuFile->addAction(actCopyPath);
        menuFile->addSeparator();
        menuFile->addAction(actQuit);

        // -- Edit ------------------------------------------------------------------
        QMenu *menuEdit = bar->addMenu(QStringLiteral("Bearbeiten"));
        struct EditOp {
            QString label;
            void (QsciScintilla::*member)();
            QKeySequence shortcut;
        };
        const QVector<EditOp> editOps = {
            {QStringLiteral("Rückgängig"),  &QsciScintilla::undo, QKeySequence::Undo},
            {QStringLiteral("Wiederholen"), &QsciScintilla::redo, QKeySequence::Redo},
            {QStringLiteral("Ausschneiden"), &QsciScintilla::cut,  QKeySequence::Cut},
            {QStringLiteral("Kopieren"),    &QsciScintilla::copy, QKeySequence::Copy},
            {QStringLiteral("Einfügen"),    &QsciScintilla::paste, QKeySequence::Paste},
        };
        for (const EditOp &op : editOps) {
            QAction *act = menuEdit->addAction(op.label);
            act->setShortcut(op.shortcut);
            connect(act, &QAction::triggered, this, [this, member = op.member]{
                if (Editor *ed = currentEditor())
                    (ed->*member)();
            });
        }
        menuEdit->addSeparator();
        QAction *actAll = menuEdit->addAction(QStringLiteral("Alles auswählen"));
        actAll->setShortcut(QKeySequence(QStringLiteral("Ctrl+A")));
        connect(actAll, &QAction::triggered, this, [this]{
            if (Editor *ed = currentEditor())
                ed->selectAll(true);
        });

        // Line operations
        auto addSimple = [this](QMenu *menu, const QString &label,
                                const QString &shortcut,
                                void (MainWindow::*fn)()) {
            QAction *act = menu->addAction(label);
            if (!shortcut.isEmpty())
                act->setShortcut(QKeySequence(shortcut));
            connect(act, &QAction::triggered, this, [this, fn]{
                (this->*fn)();
            });
            return act;
        };
        QMenu *menuLines =
            menuEdit->addMenu(QStringLiteral("Zeilenoperationen"));
        addSimple(menuLines, QStringLiteral("Zeile duplizieren"),
                  QStringLiteral("Ctrl+D"), &MainWindow::duplicateLine);
        addSimple(menuLines, QStringLiteral("Zeile loeschen"),
                  QStringLiteral("Ctrl+L"), &MainWindow::deleteLine);
        addSimple(menuLines, QStringLiteral("Zeile nach oben verschieben"),
                  QStringLiteral("Ctrl+Shift+Up"), &MainWindow::moveLineUp);
        addSimple(menuLines, QStringLiteral("Zeile nach unten verschieben"),
                  QStringLiteral("Ctrl+Shift+Down"), &MainWindow::moveLineDown);
        menuLines->addSeparator();
        addSimple(menuLines, QStringLiteral("Zeilen aufsteigend sortieren"),
                  QString(), &MainWindow::sortLinesAsc);
        addSimple(menuLines, QStringLiteral("Zeilen absteigend sortieren"),
                  QString(), &MainWindow::sortLinesDesc);
        addSimple(menuLines, QStringLiteral("Doppelte Zeilen entfernen"),
                  QString(), &MainWindow::uniqueLines);
        menuLines->addSeparator();
        addSimple(menuLines,
                  QStringLiteral("Nachfolgende Leerzeichen entfernen"),
                  QString(), &MainWindow::trimTrailing);
        addSimple(menuLines,
                  QStringLiteral("Leerzeichen an beiden Enden entfernen"),
                  QString(), &MainWindow::trimBoth);

        QMenu *menuCase =
            menuEdit->addMenu(QStringLiteral("Gross-/Kleinschreibung"));
        addSimple(menuCase, QStringLiteral("GROSSBUCHSTABEN"),
                  QStringLiteral("Ctrl+Shift+U"), &MainWindow::upperCase);
        addSimple(menuCase, QStringLiteral("kleinbuchstaben"),
                  QStringLiteral("Ctrl+U"), &MainWindow::lowerCase);
        addSimple(menuCase, QStringLiteral("Titelschreibweise"),
                  QString(), &MainWindow::titleCase);

        menuEdit->addSeparator();
        QMenu *menuIndent = menuEdit->addMenu(QStringLiteral("Einzug"));
        // no window shortcuts here: Tab/Shift+Tab must reach the editor
        // (QsciScintilla handles indent/outdent natively)
        addSimple(menuIndent, QStringLiteral("Auswahl einruecken"),
                  QString(), &MainWindow::indentSelection);
        addSimple(menuIndent, QStringLiteral("Auswahl ausruecken"),
                  QString(), &MainWindow::outdentSelection);

        menuEdit->addSeparator();
        QAction *actComment = mkAction(
            QStringLiteral("Zeilenkommentar umschalten (Ctrl+Q)"),
            QKeySequence(QStringLiteral("Ctrl+Q")));
        connect(actComment, &QAction::triggered, this,
                [this]{ toggleLineComment(); });
        menuEdit->addAction(actComment);

        // -- Search -----------------------------------------------------------------
        QMenu *menuSearch = bar->addMenu(QStringLiteral("Suche"));
        QAction *actFind = menuSearch->addAction(QStringLiteral("Suchen ..."));
        actFind->setShortcut(QKeySequence(QStringLiteral("Ctrl+F")));
        connect(actFind, &QAction::triggered, this, [this]{ showFindDialog(); });

        QAction *actFindNext = menuSearch->addAction(QStringLiteral("Weitersuchen"));
        actFindNext->setShortcut(QKeySequence(QStringLiteral("F3")));
        connect(actFindNext, &QAction::triggered, this, [this]{ findStep(false); });

        QAction *actFindPrev = menuSearch->addAction(QStringLiteral("Rückwärts suchen"));
        actFindPrev->setShortcut(QKeySequence(QStringLiteral("Shift+F3")));
        connect(actFindPrev, &QAction::triggered, this, [this]{ findStep(true); });

        QAction *actReplace = menuSearch->addAction(QStringLiteral("Ersetzen ..."));
        actReplace->setShortcut(QKeySequence(QStringLiteral("Ctrl+H")));
        connect(actReplace, &QAction::triggered, this, [this]{ showFindDialog(); });

        menuSearch->addSeparator();
        QAction *actGoto = menuSearch->addAction(QStringLiteral("Gehe zu Zeile ..."));
        actGoto->setShortcut(QKeySequence(QStringLiteral("Ctrl+G")));
        connect(actGoto, &QAction::triggered, this, [this]{ gotoLine(); });

        menuSearch->addSeparator();
        QAction *actFindAll =
            menuSearch->addAction(QStringLiteral("Alle suchen ..."));
        connect(actFindAll, &QAction::triggered, this,
                [this]{ findAllInDocument(); });

        QAction *actInFiles =
            menuSearch->addAction(QStringLiteral("In Dateien suchen ..."));
        actInFiles->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+F")));
        connect(actInFiles, &QAction::triggered, this,
                [this]{ findInFiles(); });

        menuSearch->addSeparator();
        QMenu *menuBookmarks =
            menuSearch->addMenu(QStringLiteral("Lesezeichen"));
        QAction *actBmToggle = menuBookmarks->addAction(
            QStringLiteral("Lesezeichen umschalten"));
        actBmToggle->setShortcut(QKeySequence(QStringLiteral("Ctrl+F2")));
        connect(actBmToggle, &QAction::triggered, this,
                [this]{ toggleBookmarkCurrent(); });
        QAction *actBmNext = menuBookmarks->addAction(
            QStringLiteral("Naechstes Lesezeichen"));
        actBmNext->setShortcut(QKeySequence(QStringLiteral("F2")));
        connect(actBmNext, &QAction::triggered, this,
                [this]{ gotoBookmark(true); });
        QAction *actBmPrev = menuBookmarks->addAction(
            QStringLiteral("Vorheriges Lesezeichen"));
        actBmPrev->setShortcut(QKeySequence(QStringLiteral("Shift+F2")));
        connect(actBmPrev, &QAction::triggered, this,
                [this]{ gotoBookmark(false); });
        QAction *actBmClear = menuBookmarks->addAction(
            QStringLiteral("Alle Lesezeichen loeschen"));
        connect(actBmClear, &QAction::triggered, this,
                [this]{ clearBookmarks(); });

        menuSearch->addSeparator();
        QAction *actStats =
            menuSearch->addAction(QStringLiteral("Dokumentstatistik ..."));
        connect(actStats, &QAction::triggered, this,
                [this]{ documentStats(); });

        // -- View --------------------------------------------------------------------
        QMenu *menuView = bar->addMenu(QStringLiteral("Ansicht"));

        QAction *actZoomIn = menuView->addAction(QStringLiteral("Vergrößern"));
        actZoomIn->setShortcut(QKeySequence(QStringLiteral("Ctrl++")));
        connect(actZoomIn, &QAction::triggered, this, [this]{ zoom(1); });

        QAction *actZoomOut = menuView->addAction(QStringLiteral("Verkleinern"));
        actZoomOut->setShortcut(QKeySequence(QStringLiteral("Ctrl+-")));
        connect(actZoomOut, &QAction::triggered, this, [this]{ zoom(-1); });

        QAction *actZoomReset = menuView->addAction(QStringLiteral("Zoom zurücksetzen"));
        actZoomReset->setShortcut(QKeySequence(QStringLiteral("Ctrl+0")));
        connect(actZoomReset, &QAction::triggered, this, [this]{ zoom(0, true); });

        menuView->addSeparator();

        QAction *actMdDockAction =
            menuView->addAction(QStringLiteral("Markdown-Ansicht"));
        actMdDockAction->setCheckable(true);
        actMdDockAction->setChecked(false);
        actMdDockAction->setShortcut(QKeySequence(QStringLiteral("F9")));
        actMdDock = actMdDockAction;
        connect(actMdDockAction, &QAction::toggled, this, [this](bool on){
            if (dockMd->isVisible() != on) {
                const QSignalBlocker guard(dockMd);
                dockMd->setVisible(on);
            }
            if (on)
                renderMd();
        });

        QAction *actFullScreenFull =
            menuView->addAction(QStringLiteral("Vollbild"));
        actFullScreenFull->setCheckable(true);
        actFullScreenFull->setChecked(isFullScreen());
        actFullScreenFull->setShortcut(QKeySequence(QStringLiteral("F11")));
        connect(actFullScreenFull, &QAction::toggled, this, [this](bool on){
            if (on)
                showFullScreen();
            else
                showNormal();
        });

        QAction *actOnTop =
            menuView->addAction(QStringLiteral("Immer im Vordergrund"));
        actOnTop->setCheckable(true);
        actOnTop->setChecked(windowFlags().testFlag(Qt::WindowStaysOnTopHint));
        actOnTop->setShortcut(QKeySequence(QStringLiteral("F12")));
        connect(actOnTop, &QAction::toggled, this, [this](bool on){
            if (windowFlags().testFlag(Qt::WindowStaysOnTopHint) == on)
                return;
            const bool shown = isVisible();
            setWindowFlag(Qt::WindowStaysOnTopHint, on);
            setVisible(shown);
        });

        menuView->addSeparator();

        QAction *actLineno = menuView->addAction(QStringLiteral("Zeilennummern"));
        actLineno->setCheckable(true);
        actLineno->setChecked(flagLineno);
        connect(actLineno, &QAction::toggled, this, [this](bool on){
            flagLineno = on;
            for (Editor *ed : editors)
                ed->setMarginLineNumbers(0, on);
        });

        QAction *actWrap = menuView->addAction(QStringLiteral("Zeilenumbruch"));
        actWrap->setCheckable(true);
        actWrap->setChecked(flagWrap);
        connect(actWrap, &QAction::toggled, this, [this](bool on){
            flagWrap = on;
            for (Editor *ed : editors)
                ed->setWrapMode(on ? QsciScintilla::WrapWord
                                   : QsciScintilla::WrapNone);
        });

        QAction *actWs = menuView->addAction(QStringLiteral("Leerzeichen anzeigen"));
        actWs->setCheckable(true);
        actWs->setChecked(flagWs);
        connect(actWs, &QAction::toggled, this, [this](bool on){
            flagWs = on;
            for (Editor *ed : editors)
                ed->SendScintilla(QsciScintillaBase::SCI_SETVIEWWS, on ? 1 : 0);
        });

        QAction *actGuides = menuView->addAction(QStringLiteral("Einrückungshilfen"));
        actGuides->setCheckable(true);
        actGuides->setChecked(flagGuides);
        connect(actGuides, &QAction::toggled, this, [this](bool on){
            flagGuides = on;
            for (Editor *ed : editors)
                ed->SendScintilla(
                    QsciScintillaBase::SCI_SETINDENTATIONGUIDES, on ? 3 : 0);
        });

        menuView->addSeparator();

        QMenu *menuTheme = menuView->addMenu(QStringLiteral("Design"));
        auto *themeGroup = new QActionGroup(this);
        for (const Theme &th : themes()) {
            QAction *act = themeGroup->addAction(QLatin1String(th.label));
            act->setCheckable(true);
            act->setChecked(themeKey == QLatin1String(th.key));
            connect(act, &QAction::triggered, this,
                    [this, key = QLatin1String(th.key)]{ setTheme(key); });
            menuTheme->addAction(act);
        }

        // Language menu generated from the central registry, grouped by
        // category submenus so that 100+ entries stay navigable.
        QMenu *menuLang = menuView->addMenu(QStringLiteral("Sprache"));
        auto *langGroup = new QActionGroup(this);
        QAction *actPlain = langGroup->addAction(QStringLiteral("Normaltext"));
        actPlain->setCheckable(true);
        actPlain->setChecked(true);
        connect(actPlain, &QAction::triggered, this, [this]{
            if (Editor *ed = currentEditor())
                applyLexer(ed, QString());
        });
        menuLang->addAction(actPlain);
        menuLang->addSeparator();
        for (const char *cat : npplx::categories()) {
            QMenu *sub = menuLang->addMenu(QLatin1String(cat));
            for (const npplx::LangDef &d : npplx::languages()) {
                if (qstrcmp(d.category, cat) != 0)
                    continue;
                const QString name = QLatin1String(d.name);
                QAction *act = langGroup->addAction(name);
                act->setCheckable(true);
                connect(act, &QAction::triggered, this, [this, name]{
                    if (Editor *ed = currentEditor())
                        applyLexer(ed, name);
                });
                sub->addAction(act);
            }
        }

        // -- Run -------------------------------------------------------------------
        QMenu *menuRun = bar->addMenu(QStringLiteral("Ausfuehren"));
        actRun = menuRun->addAction(QStringLiteral("Ausfuehren (F5)"));
        actRun->setShortcut(QKeySequence(QStringLiteral("F5")));
        actRun->setIcon(style()->standardIcon(QStyle::SP_MediaPlay));
        actRun->setProperty("accent", QStringLiteral("run"));
        connect(actRun, &QAction::triggered, this, [this]{ runCurrent(); });

        actRunStop = menuRun->addAction(QStringLiteral("Ausfuehrung stoppen"));
        actRunStop->setShortcut(QKeySequence(QStringLiteral("Shift+F5")));
        actRunStop->setIcon(style()->standardIcon(QStyle::SP_MediaStop));
        actRunStop->setProperty("accent", QStringLiteral("stop"));
        connect(actRunStop, &QAction::triggered, this, [this]{ stopRun(); });

        menuRun->addSeparator();
        actRunEnabled = menuRun->addAction(
            QStringLiteral("Code-Ausfuehrung erlauben (opt-in)"));
        actRunEnabled->setCheckable(true);
        actRunEnabled->setChecked(runEnabled);
        connect(actRunEnabled, &QAction::toggled, this, [this](bool on){
            runEnabled = on;
            settings.setValue(QStringLiteral("run/enabled"), on);
            setRunUi(runProc && runProc->state() != QProcess::NotRunning);
            statusBar()->showMessage(on
                ? QStringLiteral("Code-Ausfuehrung aktiviert.")
                : QStringLiteral("Code-Ausfuehrung deaktiviert."), 4000);
        });
        actRunContainer = menuRun->addAction(
            QStringLiteral("In Docker-Container ausfuehren (erfordert Docker)"));
        actRunContainer->setCheckable(true);
        actRunContainer->setChecked(runContainer);
        connect(actRunContainer, &QAction::toggled, this, [this](bool on){
            runContainer = on;
            settings.setValue(QStringLiteral("run/container"), on);
        });
        menuRun->addSeparator();
        QAction *actOutDock = menuRun->addAction(QStringLiteral("Ausgabe-Panel anzeigen"));
        actOutDock->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+O")));
        connect(actOutDock, &QAction::triggered, this, [this]{
            dockOut->setVisible(true);
        });
        setRunUi(false);

        // -- Encoding & line endings ----------------------------------------------
        QMenu *menuEnc = bar->addMenu(QStringLiteral("Codierung"));
        auto *encGroup = new QActionGroup(this);
        const QVector<QPair<QString, QString>> encEntries = {
            {QStringLiteral("utf-8"), QStringLiteral("UTF-8")},
            {QStringLiteral("ansi"),   QStringLiteral("ANSI (ISO-8859-1)")},
        };
        for (const auto &entry : encEntries) {
            QAction *act = encGroup->addAction(entry.second);
            act->setCheckable(true);
            connect(act, &QAction::triggered, this, [this, key = entry.first]{
                if (Editor *ed = currentEditor())
                    ed->encoding = key;
                updateStatus();
            });
            menuEnc->addAction(act);
        }

        QMenu *menuEol = bar->addMenu(QStringLiteral("Zeilenende"));
        auto *eolGroup = new QActionGroup(this);
        const QVector<QPair<QsciScintilla::EolMode, QString>> eolEntries = {
            {QsciScintilla::EolUnix,    QStringLiteral("Unix (LF)")},
            {QsciScintilla::EolWindows, QStringLiteral("Windows (CRLF)")},
            {QsciScintilla::EolMac,    QStringLiteral("Klassisches Mac (CR)")},
        };
        for (const auto &entry : eolEntries) {
            QAction *act = eolGroup->addAction(entry.second);
            act->setCheckable(true);
            connect(act, &QAction::triggered, this,
                    [this, mode = entry.first]{
                        if (Editor *ed = currentEditor()) {
                            ed->convertEols(mode);
                            ed->setEolMode(mode);
                        }
                        updateStatus();
                    });
            menuEol->addAction(act);
        }

        // -- Help --------------------------------------------------------------------
        QMenu *menuHelp = bar->addMenu(QStringLiteral("Hilfe"));
        QAction *actAbout = menuHelp->addAction(QStringLiteral("Über NppLX"));
        connect(actAbout, &QAction::triggered, this, [this]{
            QMessageBox::about(this, QStringLiteral("Über NppLX"),
                QStringLiteral(
                    "<p><b>NppLX 1.2.0</b> ist ein Tabbed-Texteditor im Stil von "
                    "Notepad++ für Linux.</p>"
                    "<p>Syntax-Highlighting für %1 Sprachen, optionaler "
                    "Code-Runner (lokal oder im Docker-Container), "
                    "erweiterte Suche/Ersetzen, Markdown-Vorschau, "
                    "PDF-Export u.v.m.</p>"
                    "<p>Editor-Komponente: Scintilla (QScintilla), "
                    "UI-Framework: Qt.</p>"
                    "<p>Lizenz: GPL-3.0-or-later. Unabhängige "
                    "Neuimplementierung; kein Bestandteil von Notepad++ und "
                    "von dessen Herstellern nicht unterstützt.</p>")
                    .arg(npplx::languages().size()));
        });

        // -- Toolbar --------------------------------------------------------------------
        QToolBar *toolbar = addToolBar(QStringLiteral("Haupt-Symbolleiste"));
        toolbar->setMovable(false);
        toolbar->setIconSize(QSize(16, 16));
        toolbar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        toolbar->addAction(actNew);
        toolbar->addAction(actOpen);
        toolbar->addAction(actSave);
        toolbar->addAction(actSaveAll);
        toolbar->addSeparator();
        toolbar->addAction(actFind);
        toolbar->addAction(actReplace);
        toolbar->addSeparator();
        toolbar->addAction(actRun);
        toolbar->addAction(actRunStop);
    }
};

// ---------------------------------------------------------------------------
// FindReplaceDialog implementation
// ---------------------------------------------------------------------------

FindReplaceDialog::FindReplaceDialog(MainWindow *main)
    : QDialog(main)
    , main(main)
    , opts(QStringLiteral("NppLX"), QStringLiteral("NppLX"))
{
    setWindowTitle(QStringLiteral("Suchen / Ersetzen"));
    setModal(false);
    setMinimumWidth(460);

    auto *layout = new QGridLayout(this);
    editFind = new QLineEdit(this);
    editFind->setPlaceholderText(QStringLiteral("Suchen nach"));
    editReplace = new QLineEdit(this);
    editReplace->setPlaceholderText(QStringLiteral("Ersetzen mit"));
    layout->addWidget(new QLabel(QStringLiteral("Suchen:"), this), 0, 0);
    layout->addWidget(editFind, 0, 1);
    layout->addWidget(new QLabel(QStringLiteral("Ersetzen:"), this), 1, 0);
    layout->addWidget(editReplace, 1, 1);

    checkCase = new QCheckBox(QStringLiteral("Groß-/Kleinschreibung"), this);
    checkWord = new QCheckBox(QStringLiteral("Ganzes Wort"), this);
    checkRegex = new QCheckBox(QStringLiteral("Regulärer Ausdruck"), this);
    checkHighlight = new QCheckBox(QStringLiteral("Alle Treffer markieren"), this);
    checkSelection = new QCheckBox(QStringLiteral("Nur in Auswahl"), this);
    auto *options = new QHBoxLayout;
    options->addWidget(checkCase);
    options->addWidget(checkWord);
    options->addWidget(checkRegex);
    auto *options2 = new QHBoxLayout;
    options2->addWidget(checkHighlight);
    options2->addWidget(checkSelection);
    labelCount = new QLabel(this);
    options2->addWidget(labelCount, 1);
    layout->addLayout(options, 2, 0, 1, 2);
    layout->addLayout(options2, 3, 0, 1, 2);

    auto *btnNext = new QPushButton(QStringLiteral("Weitersuchen"), this);
    auto *btnPrev = new QPushButton(QStringLiteral("Rückwärts"), this);
    auto *btnReplace = new QPushButton(QStringLiteral("Ersetzen"), this);
    auto *btnReplaceNext = new QPushButton(QStringLiteral("Ersetzen & weiter"), this);
    auto *btnReplaceAll = new QPushButton(QStringLiteral("Alle ersetzen"), this);
    auto *btnCount = new QPushButton(QStringLiteral("Zaehlen"), this);
    auto *btnClose = new QPushButton(QStringLiteral("Schließen"), this);

    auto *buttons = new QHBoxLayout;
    buttons->addWidget(btnNext);
    buttons->addWidget(btnPrev);
    buttons->addWidget(btnReplace);
    buttons->addWidget(btnReplaceNext);
    auto *buttons2 = new QHBoxLayout;
    buttons2->addWidget(btnReplaceAll);
    buttons2->addWidget(btnCount);
    buttons2->addWidget(btnClose);
    layout->addLayout(buttons, 4, 0, 1, 2);
    layout->addLayout(buttons2, 5, 0, 1, 2);

    connect(btnNext, &QPushButton::clicked, this,
            [this]{ findFrom(false); });
    connect(btnPrev, &QPushButton::clicked, this,
            [this]{ findFrom(true); });
    connect(editFind, &QLineEdit::returnPressed, this,
            [this]{ findFrom(false); });
    connect(btnReplace, &QPushButton::clicked, this,
            [this]{ replaceOne(); });
    connect(btnReplaceNext, &QPushButton::clicked, this, [this]{
        replaceOne();
        findFrom(false);
    });
    connect(btnReplaceAll, &QPushButton::clicked, this,
            [this]{ replaceAll(); });
    connect(btnCount, &QPushButton::clicked, this, [this]{ updateCount(); });
    connect(btnClose, &QPushButton::clicked, this, &QWidget::hide);

    auto *escape = new QShortcut(QKeySequence(QStringLiteral("Escape")), this);
    connect(escape, &QShortcut::activated, this, &QWidget::hide);

    // live updates while typing / toggling options
    for (QCheckBox *cb : {checkCase, checkWord, checkRegex,
                          checkHighlight, checkSelection}) {
        connect(cb, &QCheckBox::toggled, this, [this]{ refreshHighlight(); updateCount(); saveOpts(); });
    }
    connect(editFind, &QLineEdit::textChanged, this, [this]{
        refreshHighlight(); updateCount();
    });

    loadOpts();
    updateCount();
}

void FindReplaceDialog::loadOpts()
{
    checkCase->setChecked(opts.value(QStringLiteral("find/case"), false).toBool());
    checkWord->setChecked(opts.value(QStringLiteral("find/word"), false).toBool());
    checkRegex->setChecked(opts.value(QStringLiteral("find/regex"), false).toBool());
    checkHighlight->setChecked(opts.value(QStringLiteral("find/highlight"), true).toBool());
    checkSelection->setChecked(opts.value(QStringLiteral("find/selection"), false).toBool());
}

void FindReplaceDialog::saveOpts()
{
    opts.setValue(QStringLiteral("find/case"), checkCase->isChecked());
    opts.setValue(QStringLiteral("find/word"), checkWord->isChecked());
    opts.setValue(QStringLiteral("find/regex"), checkRegex->isChecked());
    opts.setValue(QStringLiteral("find/highlight"), checkHighlight->isChecked());
    opts.setValue(QStringLiteral("find/selection"), checkSelection->isChecked());
}

void FindReplaceDialog::refreshHighlight()
{
    Editor *ed = main->currentEditor();
    main->highlightMatches(ed, editFind->text(), checkRegex->isChecked(),
                           checkCase->isChecked(), checkWord->isChecked(),
                           checkHighlight->isChecked());
}

void FindReplaceDialog::updateCount()
{
    Editor *ed = main->currentEditor();
    if (!ed || editFind->text().isEmpty()) {
        labelCount->setText(QStringLiteral("0 Treffer"));
        return;
    }
    const int n = main->countMatches(ed, editFind->text(),
                                     checkRegex->isChecked(),
                                     checkCase->isChecked(),
                                     checkWord->isChecked());
    labelCount->setText(QStringLiteral("%1 Treffer").arg(n));
}

void FindReplaceDialog::findFrom(bool backward)
{
    Editor *ed = main->currentEditor();
    if (!ed)
        return;
    const QString pattern = editFind->text();
    if (pattern.isEmpty())
        return;
    int line = 0, index = 0;
    ed->getCursorPosition(&line, &index);
    long selStart = -1, selEnd = -1;
    if (checkSelection->isChecked() && ed->hasSelectedText()) {
        selStart = ed->SendScintilla(QsciScintillaBase::SCI_GETSELECTIONSTART);
        selEnd   = ed->SendScintilla(QsciScintillaBase::SCI_GETSELECTIONEND);
    }
    // search until a match inside the (optional) selection range is found
    for (int guard = 0; guard < 100000; ++guard) {
        if (!ed->findFirst(pattern, checkRegex->isChecked(),
                           checkCase->isChecked(), checkWord->isChecked(),
                           false, !backward, line, index))
            break;
        if (selStart < 0)
            return;   // match found, no range restriction
        const long mStart = ed->SendScintilla(
            QsciScintillaBase::SCI_GETSELECTIONSTART);
        const long mEnd = ed->SendScintilla(
            QsciScintillaBase::SCI_GETSELECTIONEND);
        if (mStart >= selStart && mEnd <= selEnd)
            return;   // match inside the selection
        // advance past this match and keep looking
        const int l = static_cast<int>(ed->SendScintilla(
            QsciScintillaBase::SCI_LINEFROMPOSITION, mEnd));
        const long lineStart = ed->SendScintilla(
            QsciScintillaBase::SCI_POSITIONFROMLINE, l);
        line = l;
        index = static_cast<int>(mEnd - lineStart);
        if (mEnd == mStart)
            ++index;
    }
    main->statusBar()->showMessage(
        QStringLiteral("Keine weiteren Treffer."), 4000);
}

void FindReplaceDialog::replaceOne()
{
    Editor *ed = main->currentEditor();
    if (!ed)
        return;
    if (!(ed->hasSelectedText() && ed->selectedText() == editFind->text())) {
        int line = 0, index = 0;
        ed->getCursorPosition(&line, &index);
        if (!ed->findFirst(editFind->text(), checkRegex->isChecked(),
                           checkCase->isChecked(), checkWord->isChecked(),
                           false, true, line, index)) {
            main->statusBar()->showMessage(
                QStringLiteral("Keine weiteren Treffer."), 4000);
            return;
        }
    }
    ed->replace(editReplace->text());
    refreshHighlight();
    updateCount();
}

void FindReplaceDialog::replaceAll()
{
    Editor *ed = main->currentEditor();
    if (!ed)
        return;
    const QString pattern = editFind->text();
    if (pattern.isEmpty())
        return;

    // optional range restriction to the current selection
    long selStart = 0, selEnd = -1;
    if (checkSelection->isChecked() && ed->hasSelectedText()) {
        selStart = ed->SendScintilla(QsciScintillaBase::SCI_GETSELECTIONSTART);
        selEnd   = ed->SendScintilla(QsciScintillaBase::SCI_GETSELECTIONEND);
    }

    // "Alle ersetzen" starts at the beginning of the document
    // (like Notepad++), not at the cursor.
    int line = 0, index = 0;
    int count = 0;
    ed->beginUndoAction();
    while (count < 100000) {
        if (!ed->findFirst(pattern, checkRegex->isChecked(),
                           checkCase->isChecked(), checkWord->isChecked(),
                           false, true, line, index))
            break;
        const long mStart = ed->SendScintilla(
            QsciScintillaBase::SCI_GETSELECTIONSTART);
        const long mEnd = ed->SendScintilla(
            QsciScintillaBase::SCI_GETSELECTIONEND);
        if (selEnd >= 0) {
            if (mStart < selStart) {
                // before the selection: skip, keep searching
                const int l = static_cast<int>(ed->SendScintilla(
                    QsciScintillaBase::SCI_LINEFROMPOSITION, mEnd));
                const long ls = ed->SendScintilla(
                    QsciScintillaBase::SCI_POSITIONFROMLINE, l);
                line = l;
                index = static_cast<int>(mEnd - ls) + (mEnd == mStart ? 1 : 0);
                continue;
            }
            if (mEnd > selEnd)
                break;   // past the selection end: stop
        }
        const QString repl = editReplace->text();
        ed->replace(repl);
        ++count;
        if (selEnd >= 0)
            selEnd += repl.length() - (mEnd - mStart);  // keep range valid
        if (mEnd <= mStart) {
            // empty match: advance manually to avoid an infinite loop
            ed->getCursorPosition(&line, &index);
            ++index;
        } else {
            ed->getCursorPosition(&line, &index);
        }
    }
    ed->endUndoAction();
    refreshHighlight();
    updateCount();
    main->statusBar()->showMessage(
        count ? QStringLiteral("%1 Treffer ersetzt.").arg(count)
              : QStringLiteral("Keine Treffer."), 4000);
}

// ---------------------------------------------------------------------------

// Command-line mode: npplx --to-pdf <input> [output] [--plain]
// Produces a PDF without a GUI; Markdown is rendered, everything else is
// treated as plain text. Force the offscreen platform unless already set.
static bool hasToPdfFlag(int argc, char *argv[])
{
    for (int i = 1; i < argc; ++i) {
        if (qstrcmp(argv[i], "--to-pdf") == 0)
            return true;
    }
    return false;
}

int main(int argc, char *argv[])
{
    const bool convertMode = hasToPdfFlag(argc, argv);
    if (convertMode
        && qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM")) {
        qputenv("QT_QPA_PLATFORM", "offscreen");
    }

    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("NppLX"));
    QApplication::setOrganizationName(QStringLiteral("NppLX"));
    QApplication::setStyle(QStringLiteral("Fusion"));

    if (convertMode) {
        const QStringList args = QCoreApplication::arguments();
        QString inPath;
        QString outPath;
        bool plain = false;
        for (int i = 1; i < args.size(); ++i) {
            const QString a = args.at(i);
            if (a == QLatin1String("--to-pdf"))
                continue;   // the mode flag itself is not a file name
            if (a == QLatin1String("--plain"))
                plain = true;
            else if (inPath.isEmpty())
                inPath = a;
            else if (outPath.isEmpty())
                outPath = a;
        }
        if (inPath.isEmpty()) {
            QTextStream(stderr)
                << "Verwendung: npplx --to-pdf <Eingabedatei> [Ausgabe.pdf] "
                   "[--plain]\n"
                   "Markdown-Dateien werden gerendert; ohne Markdown-Endung "
                   "wird Klartext verwendet.\n";
            return 2;
        }
        if (outPath.isEmpty()) {
            outPath = QFileInfo(inPath).absolutePath() + QLatin1Char('/')
                      + QFileInfo(inPath).completeBaseName()
                      + QStringLiteral(".pdf");
        }
        return convertToPdfCli(inPath, outPath, plain);
    }

    MainWindow window;
    window.show();
    return QApplication::exec();
}
