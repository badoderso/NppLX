// NppLX - tabbed text editor in the style of Notepad++ for Linux
// C++17 / Qt6 Widgets / QScintilla (Scintilla editing component)
// License: GPL-3.0-or-later. Independent reimplementation; not a
// part of Notepad++, and not endorsed by its maintainers.

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractSpinBox>
#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QCloseEvent>
#include <QColor>
#include <QComboBox>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDesktopServices>
#include <QElapsedTimer>
#include <QEvent>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDockWidget>
#include <QDir>
#include <QDirIterator>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QFont>
#include <QFontDatabase>
#include <QGridLayout>
#include <QHash>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QInputDialog>
#include <QJsonDocument>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QMimeData>
#include <QMouseEvent>
#include <QPageLayout>
#include <QPageSize>
#include <QPdfWriter>
#include <QPalette>
#include <QPainter>
#include <QPen>
#include <QPixmap>
#include <QPolygonF>
#include <QPair>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPrintDialog>
#include <QPrinter>
#include <QProcess>
#include <QRadioButton>
#include <QSaveFile>
#include <QProxyStyle>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollBar>
#include <QSet>
#include <QSettings>
#include <QShortcut>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStandardPaths>
#include <QStatusBar>
#include <QStringDecoder>
#include <QStringEncoder>
#include <QStringList>
#include <QStyle>
#include <QStyleOption>
#include <QTabWidget>
#include <QTabBar>
#include <QTextBlock>
#include <QTextBrowser>
#include <QTextDocument>
#include <QTextStream>
#include <QThread>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QTreeWidget>
#include <QUuid>
#include <QVBoxLayout>
#include <QVector>
#include <Qsci/qsciscintilla.h>
#include <Qsci/qscicommand.h>
#include <Qsci/qscicommandset.h>
#include <Qsci/qsciglobal.h>

#if QSCINTILLA_VERSION < 0x020d00
#error "NppLX requires QScintilla >= 2.13 (Qt6 variant)."
#endif

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <functional>
#include <memory>
#include <signal.h>
#include <unistd.h>
#include <utility>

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
#include "i18n.h"
#include "version.h"

#include <string>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

namespace {

const int MaxRecent = 10;
const int DefaultFontSize = 10;
const int MinFontSize = 9;
const int MaxFontSize = 40;
const qint64 MaxFileBytes = 64LL * 1024 * 1024;
const long MaxMarkdownRenderBytes = 16 * 1024;
const int MaxFindResults = 500;
const int FindChunkMs = 8;
const int RunTimeoutMs = 60000;

// ---------------------------------------------------------------------------
// Editor themes define document colors. Shared chrome tokens keep menus,
// toolbars, docks and dialogs cohesive in every light and dark theme.
// ---------------------------------------------------------------------------

struct Theme {
    const char *key;
    const char *label;
    bool dark;
    QColor bg, fg, caret, caretLine, selBg, selFg, edge, foldFg;
};

struct Chrome {
    QColor window, panel, raised, gutter, text, secondary, border, controlBorder;
    QColor accent, accentText, hover, selected, selectedText;
    QColor primary, primaryText, code, table;
};

const std::vector<Theme> &themes()
{
    static const std::vector<Theme> T = {
        {"light", "Hell", false,
         QColor("#FFFFFF"), QColor("#1F2328"), QColor("#1F2328"),
         QColor("#F3F5F8"), QColor("#CFE2FA"), QColor("#1B2430"),
         QColor("#828E9E"), QColor("#5B6573")},
        {"dark", "Dunkel", true,
         QColor("#1E2128"), QColor("#E4E7EC"), QColor("#60A5FA"),
         QColor("#262A34"), QColor("#2D4F7C"), QColor("#F3F6FA"),
         QColor("#6E788A"), QColor("#8B95A7")},
        {"monokai", "Monokai", true,
         QColor("#272822"), QColor("#F8F8F2"), QColor("#F8F8F2"),
         QColor("#32332B"), QColor("#49483E"), QColor("#F8F8F2"),
         QColor("#8C8A78"), QColor("#A8A593")},
        {"dracula", "Dracula", true,
         QColor("#282A36"), QColor("#F8F8F2"), QColor("#F8F8F2"),
         QColor("#323546"), QColor("#44475A"), QColor("#F8F8F2"),
         QColor("#7886B3"), QColor("#9AA6D1")},
        {"nord", "Nord", true,
         QColor("#2E3440"), QColor("#E5E9F0"), QColor("#88C0D0"),
         QColor("#373E4D"), QColor("#434C5E"), QColor("#ECEFF4"),
         QColor("#7B88A1"), QColor("#9BA8BD")},
        {"solarized-light", "Solarized Hell", false,
         QColor("#FDF6E3"), QColor("#475B62"), QColor("#073642"),
         QColor("#EEE8D5"), QColor("#D6CFC0"), QColor("#073642"),
         QColor("#7B8E91"), QColor("#586E75")},
        {"gruvbox-dark", "Gruvbox Dunkel", true,
         QColor("#282828"), QColor("#EBDBB2"), QColor("#FABD2F"),
         QColor("#32302F"), QColor("#504945"), QColor("#FBF1C7"),
         QColor("#928374"), QColor("#B0A18C")},
        {"gruvbox-light", "Gruvbox Hell", false,
         QColor("#FBF1C7"), QColor("#3C3836"), QColor("#3C3836"),
         QColor("#EFE4BA"), QColor("#D5C4A1"), QColor("#282828"),
         QColor("#83735E"), QColor("#665C54")},
        {"solarized-dark", "Solarized Dunkel", true,
         QColor("#002B36"), QColor("#A5B2B2"), QColor("#FDF6E3"),
         QColor("#073642"), QColor("#144957"), QColor("#FDF6E3"),
         QColor("#6E949E"), QColor("#8FA0A1")},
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

Chrome chromeFor(const Theme &theme)
{
    const QString key = QLatin1String(theme.key);
    if (key == QLatin1String("light")) {
        return {
            QColor("#F3F4F6"), QColor("#FFFFFF"), QColor("#EAECEF"), QColor("#F8F9FB"),
            QColor("#1F2328"), QColor("#5B6573"), QColor("#D8DCE3"), QColor("#7E8897"),
            QColor("#2563EB"), QColor("#1D4ED8"),
            QColor("#E5E9F0"), QColor("#DBEAFE"), QColor("#1E3A8A"),
            QColor("#1D4ED8"), QColor("#FFFFFF"), QColor("#F1F4F8"), QColor("#EEF1F6")
        };
    }
    if (key == QLatin1String("dracula")) {
        return {
            QColor("#1E1F29"), QColor("#282A36"), QColor("#21222C"), QColor("#242632"),
            QColor("#F8F8F2"), QColor("#9AA6D1"), QColor("#383A4A"), QColor("#707A9E"),
            QColor("#BD93F9"), QColor("#BD93F9"),
            QColor("#343746"), QColor("#44475A"), QColor("#F8F8F2"),
            QColor("#6D28D9"), QColor("#FFFFFF"), QColor("#313444"), QColor("#2F3242")
        };
    }
    if (key == QLatin1String("nord")) {
        return {
            QColor("#242933"), QColor("#2E3440"), QColor("#282E3A"), QColor("#2B303B"),
            QColor("#E5E9F0"), QColor("#9BA8BD"), QColor("#3B4252"), QColor("#7B88A1"),
            QColor("#88C0D0"), QColor("#88C0D0"),
            QColor("#373E4D"), QColor("#434C5E"), QColor("#ECEFF4"),
            QColor("#2B6A85"), QColor("#FFFFFF"), QColor("#363D4B"), QColor("#343B49")
        };
    }
    if (key == QLatin1String("monokai")) {
        return {
            QColor("#1D1E19"), QColor("#272822"), QColor("#22231E"), QColor("#23241E"),
            QColor("#F8F8F2"), QColor("#A8A593"), QColor("#3C3D35"), QColor("#8C8A78"),
            QColor("#A6E22E"), QColor("#A6E22E"),
            QColor("#34352C"), QColor("#49483E"), QColor("#F8F8F2"),
            QColor("#4D7C0F"), QColor("#FFFFFF"), QColor("#31322A"), QColor("#2E2F28")
        };
    }
    if (key == QLatin1String("gruvbox-dark")) {
        return {
            QColor("#1D2021"), QColor("#282828"), QColor("#222222"), QColor("#242424"),
            QColor("#EBDBB2"), QColor("#B0A18C"), QColor("#3C3836"), QColor("#928374"),
            QColor("#FABD2F"), QColor("#FABD2F"),
            QColor("#363331"), QColor("#504945"), QColor("#FBF1C7"),
            QColor("#B45309"), QColor("#FFFFFF"), QColor("#32302F"), QColor("#302E2C")
        };
    }
    if (key == QLatin1String("gruvbox-light")) {
        return {
            QColor("#F0E6C8"), QColor("#FBF1C7"), QColor("#F2E8CA"), QColor("#F5EBC2"),
            QColor("#3C3836"), QColor("#665C54"), QColor("#D5C4A1"), QColor("#83735E"),
            QColor("#AF3A03"), QColor("#9D0006"),
            QColor("#E8DCBA"), QColor("#D5C4A1"), QColor("#282828"),
            QColor("#AF3A03"), QColor("#FFFFFF"), QColor("#EFE4BA"), QColor("#ECE0B4")
        };
    }
    if (key == QLatin1String("solarized-light")) {
        return {
            QColor("#EEE8D5"), QColor("#FDF6E3"), QColor("#F2ECDA"), QColor("#F7F0DC"),
            QColor("#475B62"), QColor("#4A5E65"), QColor("#D8D0BB"), QColor("#67797C"),
            QColor("#268BD2"), QColor("#1A5E91"),
            QColor("#E6DFCC"), QColor("#D6CFC0"), QColor("#073642"),
            QColor("#1A5E91"), QColor("#FFFFFF"), QColor("#EEE8D5"), QColor("#EAE3CE")
        };
    }
    if (key == QLatin1String("solarized-dark")) {
        return {
            QColor("#001F27"), QColor("#002B36"), QColor("#00242E"), QColor("#002630"),
            QColor("#A5B2B2"), QColor("#8FA0A1"), QColor("#0E414E"), QColor("#6E949E"),
            QColor("#2AA198"), QColor("#4EC5BC"),
            QColor("#083B48"), QColor("#144957"), QColor("#FDF6E3"),
            QColor("#156B75"), QColor("#FFFFFF"), QColor("#073642"), QColor("#06333E")
        };
    }
    // Default: refined Dark Graphite
    return {
        QColor("#16181D"), QColor("#1E2128"), QColor("#1A1D23"), QColor("#1B1E25"),
        QColor("#E4E7EC"), QColor("#8B95A7"), QColor("#2B303B"), QColor("#6E788A"),
        QColor("#60A5FA"), QColor("#7CB8FF"),
        QColor("#272B35"), QColor("#2D4F7C"), QColor("#F3F6FA"),
        QColor("#2563EB"), QColor("#FFFFFF"), QColor("#262A34"), QColor("#242831")
    };
}

// ---------------------------------------------------------------------------
// Syntax color roles — curated per theme, every token WCAG AA (>= 4.5:1).
// ---------------------------------------------------------------------------

QColor roleColor(const std::string &role, const Theme &theme)
{
    const QString key = QLatin1String(theme.key);
    struct Palette {
        const char *comment, *string_, *number, *keyword, *type, *op;
        const char *tag, *preproc, *decorator, *error, *label, *regex, *def;
    };
    Palette p;
    if (key == QLatin1String("dracula")) {
        p = {"#9AA6D1", "#F1FA8C", "#C6A4FA", "#FF79C6", "#50FA7B", "#F8F8F2",
             "#8BE9FD", "#FF79C6", "#FFB86C", "#FF6E6E", "#BD93F9", "#F1FA8C", "#F8F8F2"};
    } else if (key == QLatin1String("nord")) {
        p = {"#9BA8BD", "#A3BE8C", "#D09FB9", "#88C0D0", "#8FBCBB", "#E5E9F0",
             "#88C0D0", "#EBCB8B", "#EBCB8B", "#F08C96", "#A3BE8C", "#EBCB8B", "#E5E9F0"};
    } else if (key == QLatin1String("monokai")) {
        p = {"#A8A593", "#E6DB74", "#C6A4FA", "#FF6E99", "#66D9EF", "#F8F8F2",
             "#FF6E99", "#A6E22E", "#FD971F", "#FF7575", "#A6E22E", "#E6DB74", "#F8F8F2"};
    } else if (key == QLatin1String("gruvbox-dark")) {
        p = {"#B0A18C", "#B8BB26", "#D3869B", "#FB7B67", "#8EC07C", "#EBDBB2",
             "#83A598", "#FABD2F", "#FE8019", "#FF7D7D", "#FABD2F", "#B8BB26", "#EBDBB2"};
    } else if (key == QLatin1String("solarized-dark")) {
        p = {"#8FA0A1", "#4EC5BC", "#E097BA", "#9DB832", "#E5B53B", "#A5B2B2",
             "#66B5F2", "#EB8A60", "#E5B53B", "#F57D7B", "#4EC5BC", "#EB8A60", "#A5B2B2"};
    } else if (key == QLatin1String("light")) {
        p = {"#57606A", "#0A6640", "#953800", "#1D4ED8", "#6F42C1", "#1F2328",
             "#116329", "#8250DF", "#9A6700", "#CF222E", "#8250DF", "#0A3069", "#1F2328"};
    } else if (key == QLatin1String("gruvbox-light")) {
        p = {"#665C54", "#4E680D", "#8F3F71", "#9D0006", "#076678", "#3C3836",
             "#076678", "#AF3A03", "#9F5B00", "#9D0006", "#6A650B", "#356849", "#3C3836"};
    } else if (key == QLatin1String("solarized-light")) {
        p = {"#586E75", "#1F6F69", "#A6326E", "#1A5E91", "#6C4FB3", "#475B62",
             "#1A5E91", "#9D4214", "#7D5D00", "#B42B28", "#4D6600", "#9D4214", "#475B62"};
    } else {
        // Default: refined Dark Graphite
        p = {"#8B95A7", "#98D19A", "#F2BA7B", "#7CB8FF", "#5CD6C6", "#E4E7EC",
             "#7CB8FF", "#C9A0FF", "#F2BA7B", "#FF8A80", "#C9A0FF", "#E5A3A3", "#E4E7EC"};
    }
    if (role == "comment")   return QColor(p.comment);
    if (role == "string")    return QColor(p.string_);
    if (role == "number")    return QColor(p.number);
    if (role == "keyword")   return QColor(p.keyword);
    if (role == "type")      return QColor(p.type);
    if (role == "operator")  return QColor(p.op);
    if (role == "tag")       return QColor(p.tag);
    if (role == "preproc")   return QColor(p.preproc);
    if (role == "decorator") return QColor(p.decorator);
    if (role == "error")     return QColor(p.error);
    if (role == "label")     return QColor(p.label);
    if (role == "regex")     return QColor(p.regex);
    return QColor(p.def);
}

QColor roleColor(const std::string &role, bool dark)
{
    return roleColor(role, themeByKey(dark ? QStringLiteral("dark")
                                           : QStringLiteral("light")));
}

// Classify a Scintilla style of a lexer into a color role using the lexer's
// own style description. Covers code lexers, Markdown, Diff, JSON, YAML, CSS.
std::string roleForStyleDescription(const QString &desc)
{
    const QString d = desc.toLower();
    if (d.contains(QLatin1String("comment")) || d.contains(QLatin1String("doc comment"))
        || d.contains(QLatin1String("blockquote")) || d == QLatin1String("quote"))
        return "comment";
    if (d.contains(QLatin1String("string")) || d.contains(QLatin1String("character"))
        || d.contains(QLatin1String("verbatim")) || d.contains(QLatin1String("triple"))
        || d.contains(QLatin1String("code")) || d.contains(QLatin1String("prechar")))
        return "string";
    if (d.contains(QLatin1String("number")) || d.contains(QLatin1String("added"))
        || d.contains(QLatin1String("plus")))
        return "number";
    if (d.contains(QLatin1String("header")) || d.contains(QLatin1String("position")))
        return "keyword";
    if (d.contains(QLatin1String("strong")) || d.contains(QLatin1String("bold")))
        return "type";
    if (d.contains(QLatin1String("emphasis")) || d.contains(QLatin1String("italic"))
        || d == QLatin1String("em") || d.startsWith(QLatin1String("em "))
        || d.contains(QLatin1String("decorator")) || d.contains(QLatin1String("annotation")))
        return "decorator";
    if (d.contains(QLatin1String("link")) || d.contains(QLatin1String("uri"))
        || d.contains(QLatin1String("tag")) || d.contains(QLatin1String("attribute"))
        || d.contains(QLatin1String("entity")) || d.contains(QLatin1String("property"))
        || d.contains(QLatin1String("key")) || d.contains(QLatin1String("target"))
        || d.contains(QLatin1String("section")) || d.contains(QLatin1String("variable")))
        return "tag";
    if (d.contains(QLatin1String("keyword")) || d.contains(QLatin1String("word")))
        return "keyword";
    if (d.contains(QLatin1String("class")) || d.contains(QLatin1String("type"))
        || d.contains(QLatin1String("interface")) || d.contains(QLatin1String("struct"))
        || d.contains(QLatin1String("enum")))
        return "type";
    if (d.contains(QLatin1String("operator")) || d.contains(QLatin1String("list"))
        || d.contains(QLatin1String("rule")) || d.contains(QLatin1String("hr")))
        return "operator";
    if (d.contains(QLatin1String("preprocessor")) || d.contains(QLatin1String("directive"))
        || d.contains(QLatin1String("pseudo")))
        return "preproc";
    if (d.contains(QLatin1String("error")) || d.contains(QLatin1String("bad"))
        || d.contains(QLatin1String("deleted")) || d.contains(QLatin1String("minus"))
        || d.contains(QLatin1String("strike")))
        return "error";
    if (d.contains(QLatin1String("label")))
        return "label";
    if (d.contains(QLatin1String("regex")))
        return "regex";
    return "default";
}

double relativeLuminance(const QColor &color)
{
    const auto linear = [](qreal value) {
        return value <= 0.04045
            ? value / 12.92
            : std::pow((value + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * linear(color.redF())
         + 0.7152 * linear(color.greenF())
         + 0.0722 * linear(color.blueF());
}

double contrastRatio(const QColor &first, const QColor &second)
{
    const double a = relativeLuminance(first);
    const double b = relativeLuminance(second);
    return (std::max(a, b) + 0.05) / (std::min(a, b) + 0.05);
}

QIcon tabCloseIcon(const Theme &theme)
{
    QPixmap pixmap(24, 24);
    pixmap.setDevicePixelRatio(2.0);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(QPen(chromeFor(theme).secondary, 1.3,
                        Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(QPointF(3.0, 3.0), QPointF(9.0, 9.0));
    painter.drawLine(QPointF(9.0, 3.0), QPointF(3.0, 9.0));
    return QIcon(pixmap);
}

QIcon dockControlIcon(bool isClose, bool isFloating, const Theme &theme)
{
    QPixmap pixmap(28, 28);
    pixmap.setDevicePixelRatio(2.0);
    pixmap.fill(Qt::transparent);
    QPainter p(&pixmap);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(QPen(chromeFor(theme).secondary, 1.3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    if (isClose) {
        p.drawLine(QPointF(3.5, 3.5), QPointF(10.5, 10.5));
        p.drawLine(QPointF(10.5, 3.5), QPointF(3.5, 10.5));
    } else if (isFloating) {
        p.drawRoundedRect(QRectF(2.5, 4.5, 7.0, 7.0), 1.0, 1.0);
        p.drawPolyline(QPolygonF() << QPointF(5.0, 4.5) << QPointF(5.0, 2.5)
                                   << QPointF(11.5, 2.5) << QPointF(11.5, 9.0)
                                   << QPointF(9.5, 9.0));
    } else {
        p.drawRoundedRect(QRectF(2.5, 2.5, 9.0, 9.0), 1.5, 1.5);
        p.drawLine(QPointF(2.5, 5.2), QPointF(11.5, 5.2));
    }
    return QIcon(pixmap);
}

enum class ToolbarIcon {
    New, Open, Save, SaveAll, Undo, Redo, Cut, Copy, Paste,
    Find, Replace, Wrap, Markdown, Run, Stop
};

QIcon toolbarIcon(ToolbarIcon kind, const Theme &theme)
{
    const Chrome chrome = chromeFor(theme);
    const QColor fg = kind == ToolbarIcon::Run ? chrome.accent
                    : kind == ToolbarIcon::Stop ? roleColor("error", theme)
                    : chrome.text;
    QPixmap pixmap(32, 32);
    pixmap.setDevicePixelRatio(2.0);
    pixmap.fill(Qt::transparent);
    QPainter p(&pixmap);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(QPen(fg, 1.35, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);

    switch (kind) {
    case ToolbarIcon::New:
        p.drawPolyline(QPolygonF() << QPointF(3.5, 1.8) << QPointF(9.5, 1.8)
                                   << QPointF(12.5, 4.8) << QPointF(12.5, 14.2)
                                   << QPointF(3.5, 14.2) << QPointF(3.5, 1.8));
        p.drawPolyline(QPolygonF() << QPointF(9.3, 1.8) << QPointF(9.3, 5.0)
                                   << QPointF(12.5, 5.0));
        p.drawLine(QPointF(6.0, 9.2), QPointF(10.0, 9.2));
        p.drawLine(QPointF(8.0, 7.2), QPointF(8.0, 11.2));
        break;
    case ToolbarIcon::Open:
        p.drawPolyline(QPolygonF() << QPointF(1.8, 4.0) << QPointF(6.0, 4.0)
                                   << QPointF(7.4, 5.6) << QPointF(14.2, 5.6)
                                   << QPointF(13.4, 13.0) << QPointF(2.6, 13.0)
                                   << QPointF(1.8, 4.0));
        break;
    case ToolbarIcon::Save:
        p.drawRoundedRect(QRectF(2.5, 2.2, 11.0, 11.6), 1.4, 1.4);
        p.drawRect(QRectF(5.0, 2.2, 5.5, 4.0));
        p.drawRect(QRectF(4.8, 9.2, 6.4, 4.6));
        break;
    case ToolbarIcon::SaveAll:
        p.drawPolyline(QPolygonF() << QPointF(5.0, 2.0) << QPointF(13.5, 2.0)
                                   << QPointF(13.5, 10.5));
        p.drawRoundedRect(QRectF(2.2, 4.4, 9.2, 9.6), 1.2, 1.2);
        p.drawRect(QRectF(4.2, 4.4, 4.6, 3.2));
        p.drawLine(QPointF(4.4, 11.2), QPointF(9.0, 11.2));
        break;
    case ToolbarIcon::Undo:
        p.drawPolyline(QPolygonF() << QPointF(5.5, 3.5) << QPointF(2.2, 6.8)
                                   << QPointF(5.5, 10.1));
        p.drawArc(QRectF(2.8, 6.8, 10.8, 7.2), 180 * 16, -155 * 16);
        break;
    case ToolbarIcon::Redo:
        p.drawPolyline(QPolygonF() << QPointF(10.5, 3.5) << QPointF(13.8, 6.8)
                                   << QPointF(10.5, 10.1));
        p.drawArc(QRectF(2.4, 6.8, 10.8, 7.2), 0, 155 * 16);
        break;
    case ToolbarIcon::Cut:
        p.drawEllipse(QPointF(4.4, 11.6), 2.0, 2.0);
        p.drawEllipse(QPointF(11.6, 11.6), 2.0, 2.0);
        p.drawLine(QPointF(5.8, 10.2), QPointF(12.2, 2.8));
        p.drawLine(QPointF(10.2, 10.2), QPointF(3.8, 2.8));
        break;
    case ToolbarIcon::Copy:
        p.drawRoundedRect(QRectF(5.4, 4.6, 8.2, 9.4), 1.2, 1.2);
        p.drawPolyline(QPolygonF() << QPointF(10.6, 4.6) << QPointF(10.6, 2.0)
                                   << QPointF(2.6, 2.0) << QPointF(2.6, 11.4)
                                   << QPointF(5.4, 11.4));
        break;
    case ToolbarIcon::Paste:
        p.drawRoundedRect(QRectF(3.0, 3.5, 10.0, 10.8), 1.2, 1.2);
        p.drawRoundedRect(QRectF(5.6, 1.8, 4.8, 2.8), 0.8, 0.8);
        p.drawLine(QPointF(5.2, 8.0), QPointF(10.8, 8.0));
        p.drawLine(QPointF(5.2, 10.8), QPointF(9.2, 10.8));
        break;
    case ToolbarIcon::Find:
        p.drawEllipse(QPointF(6.8, 6.8), 4.2, 4.2);
        p.drawLine(QPointF(10.0, 10.0), QPointF(13.8, 13.8));
        break;
    case ToolbarIcon::Replace:
        p.drawLine(QPointF(2.4, 5.2), QPointF(13.2, 5.2));
        p.drawPolyline(QPolygonF() << QPointF(10.6, 2.8) << QPointF(13.4, 5.2)
                                   << QPointF(10.6, 7.6));
        p.drawLine(QPointF(13.6, 10.8), QPointF(2.8, 10.8));
        p.drawPolyline(QPolygonF() << QPointF(5.4, 8.4) << QPointF(2.6, 10.8)
                                   << QPointF(5.4, 13.2));
        break;
    case ToolbarIcon::Wrap:
        p.drawLine(QPointF(2.2, 3.6), QPointF(13.8, 3.6));
        p.drawLine(QPointF(2.2, 7.8), QPointF(11.8, 7.8));
        p.drawArc(QRectF(9.6, 7.8, 4.0, 4.4), 90 * 16, -180 * 16);
        p.drawPolyline(QPolygonF() << QPointF(10.2, 10.6) << QPointF(8.6, 12.2)
                                   << QPointF(10.2, 13.6));
        p.drawLine(QPointF(2.2, 12.2), QPointF(6.4, 12.2));
        break;
    case ToolbarIcon::Markdown:
        p.drawRoundedRect(QRectF(1.6, 3.2, 12.8, 9.6), 1.5, 1.5);
        p.drawPolyline(QPolygonF() << QPointF(3.6, 10.2) << QPointF(3.6, 5.8)
                                   << QPointF(5.6, 8.4) << QPointF(7.6, 5.8)
                                   << QPointF(7.6, 10.2));
        p.drawLine(QPointF(10.8, 5.8), QPointF(10.8, 10.2));
        p.drawPolyline(QPolygonF() << QPointF(9.2, 8.6) << QPointF(10.8, 10.2)
                                   << QPointF(12.4, 8.6));
        break;
    case ToolbarIcon::Run:
        p.setBrush(fg);
        p.drawPolygon(QPolygonF() << QPointF(4.2, 2.8)
                                  << QPointF(13.0, 8.0)
                                  << QPointF(4.2, 13.2));
        break;
    case ToolbarIcon::Stop:
        p.setBrush(fg);
        p.drawRoundedRect(QRectF(3.8, 3.8, 8.4, 8.4), 1.2, 1.2);
        break;
    }
    return QIcon(pixmap);
}

// Lightweight QProxyStyle (no Q_OBJECT) painting crisp HiDPI vector checkmarks
// and radio dots so checked indicators always read cleanly across themes.
class DesktopCheckStyle final : public QProxyStyle
{
public:
    explicit DesktopCheckStyle(QStyle *base = nullptr) : QProxyStyle(base) {}

    void drawPrimitive(PrimitiveElement element, const QStyleOption *option,
                       QPainter *painter, const QWidget *widget = nullptr) const override
    {
        if (element == PE_IndicatorCheckBox && option) {
            const bool checked = option->state & State_On;
            const bool hover = option->state & State_MouseOver;
            const QColor accent = option->palette.color(QPalette::Link);
            const QColor panel = option->palette.color(QPalette::Base);
            const QColor border = hover ? accent : option->palette.color(QPalette::Mid);
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            const QRectF r = QRectF(option->rect).adjusted(1.0, 1.0, -1.0, -1.0);
            painter->setPen(QPen(checked ? accent : border, 1.2));
            painter->setBrush(checked ? accent : panel);
            painter->drawRoundedRect(r, 3.0, 3.0);
            if (checked) {
                painter->setPen(QPen(option->palette.color(QPalette::HighlightedText),
                                     1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
                painter->drawPolyline(QPolygonF()
                    << QPointF(r.left() + r.width() * 0.22, r.top() + r.height() * 0.54)
                    << QPointF(r.left() + r.width() * 0.43, r.top() + r.height() * 0.76)
                    << QPointF(r.left() + r.width() * 0.78, r.top() + r.height() * 0.26));
            }
            painter->restore();
            return;
        }
        if (element == PE_IndicatorRadioButton && option) {
            const bool checked = option->state & State_On;
            const bool hover = option->state & State_MouseOver;
            const QColor accent = option->palette.color(QPalette::Link);
            const QColor panel = option->palette.color(QPalette::Base);
            const QColor border = hover ? accent : option->palette.color(QPalette::Mid);
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            const QRectF r = QRectF(option->rect).adjusted(1.0, 1.0, -1.0, -1.0);
            painter->setPen(QPen(checked ? accent : border, 1.2));
            painter->setBrush(panel);
            painter->drawEllipse(r);
            if (checked) {
                painter->setPen(Qt::NoPen);
                painter->setBrush(accent);
                painter->drawEllipse(r.center(), r.width() * 0.28, r.height() * 0.28);
            }
            painter->restore();
            return;
        }
        QProxyStyle::drawPrimitive(element, option, painter, widget);
    }
};

QString appStyleSheet(const Theme &theme)
{
    const Chrome c = chromeFor(theme);
    QString s = QStringLiteral(R"qss(
QMainWindow, QDialog { background-color: @window@; }
QMainWindow::separator { background: @border@; width: 4px; height: 4px; border: none; }
QMainWindow::separator:hover { background: @accent@; }
QWidget { color: @text@; }
QLabel { color: @text@; background: transparent; }

QMenuBar { background-color: @window@; color: @text@; padding: 0 6px;
           border-bottom: 1px solid @border@; spacing: 2px; }
QMenuBar::item { padding: 4px 10px; margin: 2px 0; border-radius: 4px; }
QMenuBar::item:selected { background-color: @hover@; color: @text@; }
QMenu { background-color: @raised@; color: @text@; border: 1px solid @border@;
        border-radius: 6px; padding: 4px; }
QMenu::item { padding: 5px 24px 5px 10px; border-radius: 4px; }
QMenu::item:selected { background-color: @selected@; color: @selectedtext@; }
QMenu::item:disabled { color: @secondary@; }
QMenu::separator { height: 1px; background: @border@; margin: 4px 6px; }

QToolBar#mainToolBar { background-color: @window@; border: none;
           border-bottom: 1px solid @border@; spacing: 2px; padding: 3px 6px;
           min-height: 34px; }
QToolBar#mainToolBar::separator { background: @border@; width: 1px;
           height: 18px; margin: 5px 6px; }
QToolBar#mainToolBar QToolButton { background: transparent; color: @text@;
           border: 1px solid transparent; border-radius: 5px;
           padding: 4px; margin: 0; min-width: 26px; min-height: 26px; }
QToolBar#mainToolBar QToolButton:hover { background-color: @hover@; }
QToolBar#mainToolBar QToolButton:pressed,
QToolBar#mainToolBar QToolButton:checked { background-color: @selected@;
           color: @selectedtext@; border-color: @accent@; }
QToolBar#mainToolBar QToolButton:disabled { color: @secondary@; }

QTabWidget::pane { background-color: @panel@; border: none;
           padding: 0; margin: 0; border-radius: 0; }
QTabBar { background-color: @window@; min-height: 30px; }
QTabBar::tab { background-color: @window@; color: @secondary@;
           border: none; border-right: 1px solid @border@;
           border-top: 2px solid transparent;
           border-bottom: 1px solid @border@;
           padding: 0 8px 0 12px; min-width: 84px; max-width: 240px;
           min-height: 30px; margin: 0; }
QTabBar::tab:selected { background-color: @panel@; color: @text@;
           border-top: 2px solid @accent@;
           border-bottom: 1px solid @panel@; font-weight: 500; }
QTabBar::tab:hover:!selected { background-color: @hover@; color: @text@; }
QToolButton#tabCloseButton { background: transparent; border: none;
           border-radius: 4px; padding: 2px; margin: 0 2px 0 0; }
QToolButton#tabCloseButton:hover { background-color: @hover@; }
QToolButton#tabCloseButton:pressed { background-color: @selected@; }

QDockWidget { background-color: @panel@; color: @text@;
           border: none; border-left: 1px solid @border@; border-radius: 0; padding: 0; }
QWidget#dockTitleBar { background-color: @raised@; min-height: 30px;
           border-bottom: 1px solid @border@; border-radius: 0; }
QWidget#dockTitleBar QLabel, QLabel#dockTitleLabel {
           color: @secondary@; background: transparent;
           font-size: 11px; font-weight: 600; }
QToolButton#dockTitleButton { background: transparent; border: none;
           border-radius: 4px; padding: 3px; min-width: 22px; min-height: 22px; }
QToolButton#dockTitleButton:hover { background-color: @hover@; }
QPushButton#dockActionButton { background-color: @panel@; color: @accenttext@;
           border: 1px solid @border@; min-width: 44px; min-height: 20px; max-height: 22px;
           padding: 1px 10px; border-radius: 4px; font-size: 11px; font-weight: 600; }
QPushButton#dockActionButton:hover { background-color: @hover@; border-color: @accent@; }
QTextBrowser#markdownView { background-color: @panel@; border: none; padding: 0; }
QAbstractScrollArea::corner { background-color: @panel@; border: none; }
QSplitter::handle { background-color: @border@; }
QSplitter::handle:hover { background-color: @accent@; }

QStatusBar { background-color: @window@; color: @secondary@;
           border-top: 1px solid @border@; padding: 0 8px;
           min-height: 24px; max-height: 26px; font-size: 11.5px; }
QStatusBar::item { border: none; border-left: 1px solid @border@; }
QStatusBar QLabel { color: @secondary@; background: transparent; padding: 0 8px; }
QStatusBar QLabel#statusPos { color: @text@; font-weight: 500; }

QLineEdit, QPlainTextEdit, QTextEdit, QTextBrowser, QTreeWidget, QListWidget,
QComboBox, QSpinBox, QDoubleSpinBox { background-color: @panel@; color: @text@;
           border: 1px solid @border@; border-radius: 4px; padding: 4px 8px;
           selection-background-color: @selected@; selection-color: @selectedtext@; }
QLineEdit:focus, QPlainTextEdit:focus, QTextEdit:focus, QTextBrowser:focus,
QTreeWidget:focus, QListWidget:focus, QComboBox:focus, QSpinBox:focus,
QDoubleSpinBox:focus { border-color: @accent@; }
QPlainTextEdit { border: none; border-radius: 0; }
QTreeWidget, QListWidget { padding: 0; border-radius: 0; border: none; }
QTreeWidget::item, QListWidget::item { min-height: 22px; padding: 3px 6px; }
QTreeWidget::item:selected, QListWidget::item:selected { background-color: @selected@;
           color: @selectedtext@; }
QHeaderView::section { background-color: @raised@; color: @secondary@; border: none;
           border-right: 1px solid @border@; border-bottom: 1px solid @border@;
           min-height: 24px; padding: 3px 8px; font-weight: 600; font-size: 11px; }

QPushButton { background-color: @raised@; color: @text@;
           border: 1px solid @border@; border-radius: 4px;
           padding: 4px 12px; min-height: 26px; }
QPushButton:hover { background-color: @hover@; border-color: @control@; }
QPushButton:pressed { background-color: @selected@; color: @selectedtext@; }
QPushButton:focus { border-color: @accent@; }
QPushButton:disabled { color: @secondary@; }
QPushButton:default, QPushButton[primary="true"] { background-color: @primary@;
           color: @primarytext@; border-color: @primary@; font-weight: 600; }
QPushButton:default:hover, QPushButton[primary="true"]:hover {
           border-color: @accent@; }

QCheckBox, QRadioButton { color: @text@; spacing: 6px; background: transparent; }

QScrollBar:vertical { background: transparent; width: 10px; margin: 0; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 0; }
QScrollBar::handle:vertical { background: @control@; border-radius: 4px;
           min-height: 28px; margin: 2px; }
QScrollBar::handle:horizontal { background: @control@; border-radius: 4px;
           min-width: 28px; margin: 2px; }
QScrollBar::handle:hover { background: @secondary@; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }

QToolTip { background-color: @raised@; color: @text@; border: 1px solid @border@;
           border-radius: 4px; padding: 4px 8px; }
)qss");
    s.replace(QStringLiteral("@window@"), c.window.name());
    s.replace(QStringLiteral("@panel@"), c.panel.name());
    s.replace(QStringLiteral("@raised@"), c.raised.name());
    s.replace(QStringLiteral("@gutter@"), c.gutter.name());
    s.replace(QStringLiteral("@text@"), c.text.name());
    s.replace(QStringLiteral("@secondary@"), c.secondary.name());
    s.replace(QStringLiteral("@border@"), c.border.name());
    s.replace(QStringLiteral("@control@"), c.controlBorder.name());
    s.replace(QStringLiteral("@accent@"), c.accent.name());
    s.replace(QStringLiteral("@accenttext@"), c.accentText.name());
    s.replace(QStringLiteral("@hover@"), c.hover.name());
    s.replace(QStringLiteral("@selected@"), c.selected.name());
    s.replace(QStringLiteral("@selectedtext@"), c.selectedText.name());
    s.replace(QStringLiteral("@primary@"), c.primary.name());
    s.replace(QStringLiteral("@primarytext@"), c.primaryText.name());
    return s;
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
        QStringLiteral("JetBrains Mono"),
        QStringLiteral("Fira Code"),
        QStringLiteral("Cascadia Code"),
        QStringLiteral("Ubuntu Mono"),
        QStringLiteral("Noto Sans Mono"),
        QStringLiteral("Liberation Mono"),
        QStringLiteral("DejaVu Sans Mono"),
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
        setFrameShape(QFrame::NoFrame);
        setUtf8(true);
        setCaretLineVisible(true);
        setAutoIndent(true);
        setTabIndents(true);
        setBackspaceUnindents(true);
        setIndentationsUseTabs(false);
        setTabWidth(4);
        setEdgeColumn(100);
        setEdgeMode(QsciScintilla::EdgeLine);
        setScrollWidthTracking(true);
        setScrollWidth(1);
        setBraceMatching(QsciScintilla::SloppyBraceMatch);
        SendScintilla(QsciScintillaBase::SCI_SETMULTIPLESELECTION, 1);
        SendScintilla(QsciScintillaBase::SCI_SETADDITIONALSELECTIONTYPING, 1);
        SendScintilla(QsciScintillaBase::SCI_SETMULTIPASTE, 1);
        SendScintilla(QsciScintillaBase::SCI_SETVIRTUALSPACEOPTIONS, 1);
        setMarginType(0, QsciScintilla::NumberMargin);
        setMarginLineNumbers(0, true);
        setMarginType(1, QsciScintilla::SymbolMargin);
        setMarginSensitivity(1, true);
        setMarginType(2, QsciScintilla::SymbolMargin);   // bookmark margin
        setMarginSensitivity(2, true);
        bmMarker = markerDefine(QsciScintilla::Bookmark);
        if (bmMarker >= 0)
            setMarginMarkerMask(2, 1 << bmMarker);
        setFolding(QsciScintilla::BoxedTreeFoldStyle, 1);
        setAutoCompletionSource(QsciScintilla::AcsDocument);
        setAutoCompletionThreshold(2);
        // Unbind QScintilla default shortcuts that collide with MainWindow actions
        if (QsciCommandSet *cmds = standardCommands()) {
            static const QsciCommand::Command conflicted[] = {
                QsciCommand::LineDelete,
                QsciCommand::LineCopy,
                QsciCommand::LineCut,
                QsciCommand::SelectionDuplicate,
                QsciCommand::WordPartLeft,
                QsciCommand::WordPartLeftExtend,
                QsciCommand::SelectionLowerCase,
                QsciCommand::SelectionUpperCase,
                QsciCommand::ZoomIn,
                QsciCommand::ZoomOut,
            };
            for (QsciCommand::Command id : conflicted) {
                if (QsciCommand *cmd = cmds->find(id)) {
                    cmd->setKey(0);
                    cmd->setAlternateKey(0);
                }
            }
        }
    }

    QString filepath;      // empty = untitled
    QString untitledName = I18n::t(QStringLiteral("Unbenannt"));
    QString encoding = QStringLiteral("utf-8");
    QString lang;          // empty = normal text
    int bmMarker = -1;     // marker number of the bookmarks on margin 2
    bool modifiedOverride = false;
    quint64 docId = [] { static quint64 nextId = 1; return nextId++; }();

    // QScintilla ignores setModified(true). Keep metadata-only changes in a
    // separate flag while preserving Scintilla's own text savepoint state.
    bool isModified() const
    {
        return modifiedOverride || QsciScintilla::isModified();
    }

    void setModified(bool modified) override
    {
        const bool before = isModified();
        modifiedOverride = modified;
        if (!modified)
            QsciScintilla::setModified(false);
        if (before != isModified())
            emit modificationChanged(isModified());
    }

    QString baseName() const
    {
        return filepath.isEmpty() ? untitledName : QFileInfo(filepath).fileName();
    }

    QString displayTitle() const
    {
        return (isModified() ? QStringLiteral("* ") : QString()) + baseName();
    }

    void detectEol(const QString &text)
    {
        int windowsCount = 0, unixCount = 0, macCount = 0;
        for (int i = 0; i < text.size(); ++i) {
            if (text.at(i) == QLatin1Char('\r')) {
                if (i + 1 < text.size() && text.at(i + 1) == QLatin1Char('\n')) {
                    ++windowsCount;
                    ++i;
                } else {
                    ++macCount;
                }
            } else if (text.at(i) == QLatin1Char('\n')) {
                ++unixCount;
            }
        }
        QsciScintilla::EolMode mode = QsciScintilla::EolUnix;
        if (windowsCount > 0 && windowsCount >= unixCount
            && windowsCount >= macCount)
            mode = QsciScintilla::EolWindows;
        else if (macCount > unixCount && macCount > windowsCount)
            mode = QsciScintilla::EolMac;
        setEolMode(mode);
    }

    static QString encodingName(const QString &encoding)
    {
        if (encoding == QLatin1String("ansi")) return QStringLiteral("ANSI");
        if (encoding == QLatin1String("utf-8-bom")) return QStringLiteral("UTF-8 BOM");
        if (encoding == QLatin1String("utf-16-le")) return QStringLiteral("UTF-16 LE");
        if (encoding == QLatin1String("utf-16-be")) return QStringLiteral("UTF-16 BE");
        if (encoding == QLatin1String("utf-16-le-nobom"))
            return QStringLiteral("UTF-16 LE (ohne BOM, erkannt)");
        if (encoding == QLatin1String("utf-16-be-nobom"))
            return QStringLiteral("UTF-16 BE (ohne BOM, erkannt)");
        if (encoding == QLatin1String("utf-32-le")) return QStringLiteral("UTF-32 LE");
        if (encoding == QLatin1String("utf-32-be")) return QStringLiteral("UTF-32 BE");
        if (encoding == QLatin1String("utf-32-le-nobom"))
            return QStringLiteral("UTF-32 LE (ohne BOM, erkannt)");
        if (encoding == QLatin1String("utf-32-be-nobom"))
            return QStringLiteral("UTF-32 BE (ohne BOM, erkannt)");
        return QStringLiteral("UTF-8");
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

enum class RegexRunResult {
    Completed,
    InvalidPattern,
    LimitReached,
    TimeLimit,
};

namespace {

const int RegexMatchLimit = 50000;
const int RegexDepthLimit = 512;
const int RegexResultLimit = 100000;
const qint64 RegexTimeBudgetMs = 250;
const qint64 LiveSearchTimeBudgetMs = 40;
const int LiveSearchResultLimit = 10000;
const int LiveIndicatorLimit = 500;
const long LiveIndicatorMaxDocumentBytes = 256 * 1024;
const long LiveSearchMaxDocumentBytes = 1024 * 1024;
const int SearchPreviewContext = 80;
const int SearchPreviewMax = 240;

[[maybe_unused]] bool hasUserRegexLimitVerb(const QString &pattern)
{
    for (const char *verb : {"(*LIMIT_MATCH=", "(*LIMIT_DEPTH=",
                             "(*LIMIT_HEAP=", "(*LIMIT_RECURSION="}) {
        if (pattern.contains(QLatin1String(verb)))
            return true;
    }
    return false;
}

QRegularExpression buildSearchPattern(const QString &text,
                                      bool caseSensitive,
                                      bool regex = false,
                                      bool wholeWord = false)
{
    QString pattern = regex ? text : QRegularExpression::escape(text);
    if (wholeWord)
        pattern = QStringLiteral("\\b(?:%1)\\b").arg(pattern);
    if (regex) {
        // PCRE2 applies the most restrictive limit when verbs are repeated.
        // Always inject our ceiling; user verbs must never replace it with
        // zero or a higher value. This also keeps benign custom-verb searches
        // functional instead of forcing an immediate LIMIT_MATCH=0 failure.
        pattern = QStringLiteral("(*LIMIT_MATCH=%1)(*LIMIT_DEPTH=%2)%3")
            .arg(RegexMatchLimit).arg(RegexDepthLimit).arg(pattern);
    }
    QRegularExpression::PatternOptions options =
        QRegularExpression::UseUnicodePropertiesOption;
    if (regex)
        options |= QRegularExpression::MultilineOption;
    if (!caseSensitive)
        options |= QRegularExpression::CaseInsensitiveOption;
    return QRegularExpression(pattern, options);
}

int nextUtf16Position(const QString &text, int position)
{
    if (position < 0 || position >= text.size())
        return text.size();
    const ushort current = text.at(position).unicode();
    if (QChar::isHighSurrogate(current) && position + 1 < text.size()
        && QChar::isLowSurrogate(text.at(position + 1).unicode()))
        return position + 2;
    return position + 1;
}

int previousUtf16Position(const QString &text, int position)
{
    if (position <= 0 || text.isEmpty())
        return 0;
    position = qMin(position, text.size()) - 1;
    if (position > 0 && QChar::isLowSurrogate(text.at(position).unicode())
        && QChar::isHighSurrogate(text.at(position - 1).unicode()))
        return position - 1;
    return position;
}

uint codepointAt(const QString &text, int position)
{
    if (position < 0 || position >= text.size())
        return 0;
    const ushort current = text.at(position).unicode();
    if (QChar::isHighSurrogate(current) && position + 1 < text.size()
        && QChar::isLowSurrogate(text.at(position + 1).unicode())) {
        return QChar::surrogateToUcs4(current, text.at(position + 1).unicode());
    }
    return current;
}

bool isWordCharacterAt(const QString &text, int position)
{
    return position >= 0 && position < text.size()
           && QChar::isLetterOrNumber(codepointAt(text, position));
}

int codepointDistance(const QString &text, int start, int end)
{
    start = qBound(0, start, text.size());
    end = qBound(start, end, text.size());
    int count = 0;
    while (start < end) {
        start = nextUtf16Position(text, start);
        ++count;
    }
    return count;
}

int codepointLength(const QString &text)
{
    return codepointDistance(text, 0, text.size());
}

int utf16PositionForCodepoint(const QString &text, int position)
{
    int current = 0;
    int codepoint = 0;
    position = qMax(0, position);
    while (current < text.size() && codepoint < position) {
        current = nextUtf16Position(text, current);
        ++codepoint;
    }
    return current;
}

QString searchPreviewText(const QString &text, int lineStart, int lineEnd,
                          int matchStart, int matchLength)
{
    lineStart = qBound(0, lineStart, text.size());
    lineEnd = qBound(lineStart, lineEnd, text.size());
    matchStart = qBound(lineStart, matchStart, lineEnd);
    const int matchEnd = qBound(matchStart,
                                matchStart + qMax(0, matchLength), lineEnd);
    int contextStart = qMax(lineStart, matchStart - SearchPreviewContext);
    int contextEnd = qMin(lineEnd, matchEnd + SearchPreviewContext);
    if (contextEnd - contextStart > SearchPreviewMax) {
        if (matchEnd - matchStart >= SearchPreviewMax) {
            contextStart = matchStart;
            contextEnd = qMin(lineEnd, matchStart + SearchPreviewMax);
        } else {
            contextEnd = qMin(lineEnd, contextStart + SearchPreviewMax);
            if (contextEnd - contextStart < SearchPreviewMax)
                contextStart = qMax(lineStart, contextEnd - SearchPreviewMax);
        }
    }
    QString preview = text.mid(contextStart,
                               qMax(0, contextEnd - contextStart)).trimmed();
    if (contextStart > lineStart)
        preview.prepend(QStringLiteral("..."));
    if (contextEnd < lineEnd)
        preview.append(QStringLiteral("..."));
    return preview;
}

template <typename Fn>
RegexRunResult forEachRegexMatch(const QRegularExpression &regex,
                                 const QString &subject, Fn fn,
                                 int startOffset = 0,
                                 qint64 timeBudgetMs = RegexTimeBudgetMs,
                                 int resultLimit = RegexResultLimit)
{
    if (!regex.isValid())
        return RegexRunResult::InvalidPattern;
    if (startOffset < 0)
        startOffset = 0;
    if (startOffset > subject.size())
        return RegexRunResult::Completed;

    QElapsedTimer clock;
    clock.start();
    int offset = startOffset;
    int count = 0;
    while (offset >= 0 && offset <= subject.size()) {
        if (clock.elapsed() > timeBudgetMs)
            return RegexRunResult::TimeLimit;
        const QRegularExpressionMatch match = regex.match(subject, offset);
        if (!match.isValid())
            return RegexRunResult::LimitReached;
        if (!match.hasMatch())
            return RegexRunResult::Completed;
        if constexpr (std::is_same_v<std::decay_t<decltype(fn(match))>, bool>) {
            if (!fn(match))
                return RegexRunResult::Completed;
        } else {
            fn(match);
        }
        if (++count >= resultLimit)
            return RegexRunResult::LimitReached;

        const int start = match.capturedStart();
        const int end = start + match.capturedLength();
        if (end > start) {
            offset = end;
        } else if (end >= subject.size()) {
            return RegexRunResult::Completed;
        } else {
            offset = nextUtf16Position(subject, end);
        }
    }
    return RegexRunResult::Completed;
}

QString expandRegexReplacement(const QRegularExpressionMatch &match,
                               const QString &replacement)
{
    QString result;
    result.reserve(replacement.size() + match.capturedLength());
    for (int i = 0; i < replacement.size(); ++i) {
        const QChar current = replacement.at(i);
        if (current != QLatin1Char('\\') || i + 1 >= replacement.size()) {
            result.append(current);
            continue;
        }
        const QChar next = replacement.at(++i);
        if (next == QLatin1Char('\\')) {
            result.append(QLatin1Char('\\'));
        } else if (next >= QLatin1Char('0') && next <= QLatin1Char('9')) {
            const int group = next.unicode() - QLatin1Char('0').unicode();
            if (group <= match.lastCapturedIndex())
                result.append(match.captured(group));
        } else {
            result.append(QLatin1Char('\\'));
            result.append(next);
        }
    }
    return result;
}

} // namespace

class Utf16ByteMapper
{
public:
    explicit Utf16ByteMapper(const QString &text, long baseByte = 0)
        : text(text), byteCursor(baseByte), baseByteOffset(baseByte)
    {
    }

    long mapPosition(int position)
    {
        advance(position);
        return byteCursor;
    }

    QPair<long, long> mapMatch(int start, int length)
    {
        advance(start);
        const long startByte = byteCursor;
        advance(start + length);
        return {startByte, byteCursor};
    }

private:
    void advance(int target)
    {
        target = qBound(0, target, text.size());
        if (target < utf16Cursor) {
            utf16Cursor = 0;
            byteCursor = baseByteOffset;
        }
        while (utf16Cursor < target) {
            const ushort current = text.at(utf16Cursor).unicode();
            int units = 1;
            int bytes = current < 0x80 ? 1 : current < 0x800 ? 2 : 3;
            if (QChar::isHighSurrogate(current) && utf16Cursor + 1 < text.size()
                && QChar::isLowSurrogate(text.at(utf16Cursor + 1).unicode())) {
                units = 2;
                bytes = 4;
            }
            if (utf16Cursor + units > target)
                break;
            utf16Cursor += units;
            byteCursor += bytes;
        }
    }

    const QString &text;
    int utf16Cursor = 0;
    long byteCursor = 0;
    long baseByteOffset = 0;
};

namespace {

int utf16PositionForByte(const QString &text, long bytePosition)
{
    if (bytePosition <= 0 || text.isEmpty())
        return 0;
    long bytes = 0;
    int position = 0;
    while (position < text.size()) {
        const ushort current = text.at(position).unicode();
        int units = 1;
        int charBytes = current < 0x80 ? 1 : current < 0x800 ? 2 : 3;
        if (QChar::isHighSurrogate(current) && position + 1 < text.size()
            && QChar::isLowSurrogate(text.at(position + 1).unicode())) {
            units = 2;
            charBytes = 4;
        }
        if (bytes + charBytes > bytePosition)
            break;
        bytes += charBytes;
        position += units;
        if (bytes == bytePosition)
            break;
    }
    return position;
}

} // namespace

class KeyForwardEventFilter final : public QObject
{
public:
    explicit KeyForwardEventFilter(QObject *target, QObject *parent = nullptr)
        : QObject(parent), target(target)
    {
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        Q_UNUSED(watched)
        if (event->type() != QEvent::KeyPress)
            return false;
        const int key = static_cast<QKeyEvent *>(event)->key();
        if (key != Qt::Key_Up && key != Qt::Key_Down
            && key != Qt::Key_PageUp && key != Qt::Key_PageDown)
            return false;
        QCoreApplication::sendEvent(target, event);
        return true;
    }

private:
    QObject *target;
};

// Custom dock title bars keep the native drag/dock behavior: unhandled mouse
// events are explicitly ignored so they propagate to QDockWidget as documented.
class DockTitleBar final : public QWidget
{
public:
    explicit DockTitleBar(QWidget *parent = nullptr) : QWidget(parent) {}

protected:
    void mousePressEvent(QMouseEvent *event) override { event->ignore(); }
    void mouseMoveEvent(QMouseEvent *event) override { event->ignore(); }
    void mouseReleaseEvent(QMouseEvent *event) override { event->ignore(); }
    void mouseDoubleClickEvent(QMouseEvent *event) override { event->ignore(); }
};

static void installDockTitleBar(QDockWidget *dock, QLabel *title,
                                const QList<QWidget *> &actions,
                                const Theme &initialTheme)
{
    auto *bar = new DockTitleBar(dock);
    bar->setObjectName(QStringLiteral("dockTitleBar"));
    bar->setMinimumHeight(30);
    bar->setMaximumHeight(32);
    auto *layout = new QHBoxLayout(bar);
    layout->setContentsMargins(10, 3, 4, 3);
    layout->setSpacing(4);
    title->setObjectName(QStringLiteral("dockTitleLabel"));
    layout->addWidget(title, 1);
    for (QWidget *action : actions) {
        action->setObjectName(QStringLiteral("dockActionButton"));
        layout->addWidget(action);
    }

    auto *floatButton = new QToolButton(bar);
    floatButton->setObjectName(QStringLiteral("dockTitleButton"));
    floatButton->setIcon(dockControlIcon(false, false, initialTheme));
    floatButton->setIconSize(QSize(14, 14));
    floatButton->setFixedSize(24, 24);
    floatButton->setToolTip(I18n::t(QStringLiteral("Dock freischwebend umschalten")));
    floatButton->setAccessibleName(floatButton->toolTip());
    floatButton->setCursor(Qt::PointingHandCursor);
    floatButton->setProperty("dockRole", QStringLiteral("float"));
    layout->addWidget(floatButton);

    auto *closeButton = new QToolButton(bar);
    closeButton->setObjectName(QStringLiteral("dockTitleButton"));
    closeButton->setIcon(dockControlIcon(true, false, initialTheme));
    closeButton->setIconSize(QSize(14, 14));
    closeButton->setFixedSize(24, 24);
    closeButton->setToolTip(I18n::t(QStringLiteral("Schließen")));
    closeButton->setAccessibleName(closeButton->toolTip());
    closeButton->setCursor(Qt::PointingHandCursor);
    closeButton->setProperty("dockRole", QStringLiteral("close"));
    layout->addWidget(closeButton);

    QObject::connect(floatButton, &QToolButton::clicked, dock, [dock] {
        dock->setFloating(!dock->isFloating());
    });
    QObject::connect(dock, &QDockWidget::topLevelChanged, floatButton,
                     [floatButton, dock, initialTheme](bool) {
        floatButton->setIcon(dockControlIcon(false, dock->isFloating(), initialTheme));
    });
    QObject::connect(closeButton, &QToolButton::clicked, dock, &QDockWidget::close);
    dock->setTitleBarWidget(bar);
}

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

    bool findFrom(bool backward);
    void replaceOne();
    void replaceAll();
    void updateCount();
    void refreshHighlight();
    void refreshLiveResults(bool exhaustive = false);
    void resetSearchRange()
    {
        selectionEditor = nullptr;
        selectionStart = selectionEnd = -1;
        lastMatchStart = lastMatchEnd = -1;
        invalidateRegexCache();
    }

    void invalidateRegexCache(Editor *editor = nullptr)
    {
        if (editor && regexCacheEditor != editor)
            return;
        regexCacheEditor = nullptr;
        regexCachePattern.clear();
        regexCacheMatches.clear();
        regexCacheRangeStart = regexCacheRangeEnd = -1;
    }

private:
    struct CachedRegexMatch {
        long start = 0;
        long end = 0;
    };

    MainWindow *main;
    QTimer *liveTimer = nullptr;
    QSettings opts;
    QPointer<Editor> selectionEditor;
    long selectionStart = -1, selectionEnd = -1;
    long lastMatchStart = -1, lastMatchEnd = -1;
    QPointer<Editor> regexCacheEditor;
    QString regexCachePattern;
    bool regexCacheCaseSensitive = false;
    long regexCacheRangeStart = -1, regexCacheRangeEnd = -1;
    QVector<CachedRegexMatch> regexCacheMatches;
    bool selectionIsMatch(Editor *ed);
    bool findFromRegex(bool backward, long rangeStart, long rangeEnd, long next);
    void replaceAllRegex(long rangeStart, long rangeEnd);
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

static bool markdownUrlAllowed(const QString &url)
{
    const QString scheme = QUrl::fromEncoded(url.toUtf8()).scheme().toLower();
    return scheme.isEmpty() || scheme == QLatin1String("http")
           || scheme == QLatin1String("https")
           || scheme == QLatin1String("mailto");
}

static QString mdProtectFragment(QStringList &fragments, const QString &html)
{
    fragments.append(html);
    return QStringLiteral("\x01HF%1\x02").arg(fragments.size() - 1);
}

// The input is already HTML-escaped. Build links manually so every URL can
// be checked instead of interpolating an arbitrary scheme into an attribute.
static QString mdReplaceLinks(const QString &s, QStringList &fragments)
{
    static const QRegularExpression link(
        QStringLiteral("\\[([^\\]]+)\\]\\(([^)\\s]+)\\)"));
    QString out;
    int copied = 0;
    auto it = link.globalMatch(s);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        out += s.mid(copied, m.capturedStart() - copied);
        const QString label = m.captured(1);
        const QString url = m.captured(2);
        if (markdownUrlAllowed(url)) {
            out += mdProtectFragment(fragments,
                QStringLiteral("<a href=\"") + url + QStringLiteral("\">")
                + label + QStringLiteral("</a>"));
        } else {
            out += I18n::t(QStringLiteral("%1 [Link blockiert: %2]")).arg(label, url);
        }
        copied = m.capturedEnd();
    }
    out += s.mid(copied);
    return out;
}

static QString mdReplaceAutoLinks(const QString &s, QStringList &fragments)
{
    static const QRegularExpression autoLink(
        QStringLiteral("(^|\\s)(https?://[^\\s<]+)"));
    QString out;
    int copied = 0;
    auto it = autoLink.globalMatch(s);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        out += s.mid(copied, m.capturedStart() - copied);
        out += m.captured(1);
        const QString url = m.captured(2);
        out += mdProtectFragment(fragments,
            QStringLiteral("<a href=\"") + url + QStringLiteral("\">")
            + url + QStringLiteral("</a>"));
        copied = m.capturedEnd();
    }
    out += s.mid(copied);
    return out;
}

// Inline elements: code spans are protected by placeholders first,
// then images (rendered as a hint), links, bold, italic, strikethrough.
static QString mdInlinePass(QString s)
{
    // Placeholders use 0x01/0x02 as sentinels. Replace those controls in
    // user text first so a literal "\x01HF0\x02" cannot be expanded as if it
    // were a generated HTML/code fragment.
    s.replace(QLatin1Char('\x01'), QStringLiteral("\uFFFD"));
    s.replace(QLatin1Char('\x02'), QStringLiteral("\uFFFD"));

    QStringList codeSpans;
    QStringList htmlFragments;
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
    if (s.contains(QLatin1String("](")))
        s = mdReplaceLinks(s, htmlFragments);
    if (s.contains(QLatin1String("http")))
        s = mdReplaceAutoLinks(s, htmlFragments);
    static const QRegularExpression reBoldStar(QStringLiteral("\\*\\*(.+?)\\*\\*"));
    static const QRegularExpression reBoldUnd(QStringLiteral("__(.+?)__"));
    static const QRegularExpression reEmStar(QStringLiteral("\\*([^*\\s][^*]*?)\\*"));
    static const QRegularExpression reEmUnd(QStringLiteral("(^|\\W)_([^_]+)_(?=\\W|$)"));
    static const QRegularExpression reStrike(QStringLiteral("~~(.+?)~~"));
    s.replace(reBoldStar, QStringLiteral("<b>\\1</b>"));
    s.replace(reBoldUnd, QStringLiteral("<b>\\1</b>"));
    s.replace(reEmStar, QStringLiteral("<i>\\1</i>"));
    s.replace(reEmUnd, QStringLiteral("\\1<i>\\2</i>"));
    s.replace(reStrike, QStringLiteral("<s>\\1</s>"));

    for (int i = 0; i < htmlFragments.size(); ++i)
        s.replace(QStringLiteral("\x01HF%1\x02").arg(i), htmlFragments.at(i));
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
    bool codeHasLine = false;
    QString codeFence;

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
            out += QStringLiteral(
                       "<table width=\"100%\" cellspacing=\"0\" cellpadding=\"0\" "
                       "style=\"margin:10px 0;border-collapse:collapse;\">"
                       "<tr><td width=\"3\" bgcolor=\"#6E7781\" style=\"padding:0;\"></td>"
                       "<td style=\"padding:6px 12px;\"><blockquote>%1</blockquote></td></tr></table>\n")
                       .arg(markdownToHtml(quoteLines.join(QLatin1Char('\n')),
                                           depth + 1));
            quoteLines.clear();
        }
    };
    auto flushCode = [&]() {
        if (!codeBuf.isEmpty() || inCode) {
            out += QStringLiteral(
                       "<table width=\"100%\" cellspacing=\"0\" cellpadding=\"10\" "
                       "style=\"margin:10px 0;border-collapse:collapse;\">"
                       "<tr><td class=\"codecell\"><pre style=\"margin:0;padding:0;border:none;\">%1</pre>"
                       "</td></tr></table>\n")
                       .arg(codeBuf);
            codeBuf.clear();
            inCode = false;
            codeHasLine = false;
            codeFence.clear();
        }
    };
    auto flushTable = [&]() {
        if (tbl.isEmpty())
            return;
        out += QStringLiteral(
                   "<table cellspacing=\"0\" cellpadding=\"6\" "
                   "width=\"100%\" style=\"border-collapse:collapse;margin:8px 0;\">");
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
            if (ln.startsWith(codeFence)) {
                flushCode();
            } else {
                if (codeHasLine)
                    codeBuf += QLatin1Char('\n');
                codeHasLine = true;
                codeBuf += mdEscape(ln);
            }
            continue;
        }
        if (ln.startsWith(QLatin1String("```"))
            || ln.startsWith(QLatin1String("~~~"))) {
            flushAll();
            inCode = true;
            codeHasLine = false;
            codeFence = ln.left(3);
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
            QString slug = head.toLower().trimmed();
            static const QRegularExpression nonSlugRe(
                QStringLiteral("[^\\p{L}\\p{N}\\s-]+"));
            static const QRegularExpression wsSlugRe(
                QStringLiteral("[\\s]+"));
            slug.remove(nonSlugRe);
            slug.replace(wsSlugRe, QStringLiteral("-"));
            if (!slug.isEmpty()) {
                out += QStringLiteral("<h%1><a name=\"%2\" style=\"text-decoration:none;\">&#8203;</a>%3</h%1>\n")
                           .arg(level)
                           .arg(slug.toHtmlEscaped(), mdInlinePass(head));
            } else {
                out += QStringLiteral("<h%1>%2</h%1>\n")
                           .arg(level)
                           .arg(mdInlinePass(head));
            }
            continue;
        }

        if (hrRe.match(ln).hasMatch()) {
            flushAll();
            out += QStringLiteral("<hr>\n");
            continue;
        }

        m = quoteRe.match(ln);
        if (m.hasMatch()) {
            flushPara();
            flushLists();
            flushTable();
            quoteLines.append(m.captured(1));
            continue;
        }

        // Table block: header row, then separator row, then data rows
        if (tbl.isEmpty() && ln.contains(QLatin1Char('|'))
            && i + 1 < lines.size()
            && tblSepRe.match(lines.at(i + 1)).hasMatch()) {
            flushPara();
            flushLists();
            flushQuote();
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
        "body { font-family: system-ui, sans-serif; font-size: 10.5pt; "
        "line-height: 1.5; color: #1D1D1F; }\n"
        "h1 { font-size: 20pt; font-weight: 700; margin-top: 18pt; margin-bottom: 8pt; }\n"
        "h2 { font-size: 16pt; font-weight: 700; margin-top: 16pt; margin-bottom: 6pt; }\n"
        "h3 { font-size: 13pt; font-weight: 700; margin-top: 12pt; margin-bottom: 4pt; }\n"
        "h4 { font-size: 11.5pt; font-weight: 700; }\n"
        "h5 { font-size: 10.5pt; font-weight: 700; }\n"
        "h6 { font-size: 10pt; font-weight: 700; }\n"
        "p { margin-top: 0; margin-bottom: 8pt; }\n"
        "code { font-family: monospace; font-size: 9.5pt; background-color: #F0F0F2; }\n"
        "pre { font-family: monospace; font-size: 9.5pt; background-color: #F5F5F7; "
        "border: 1px solid #86868B; padding: 8pt; margin-top: 6pt; margin-bottom: 6pt; }\n"
        "blockquote { color: #6E6E73; border-left: 4px solid #86868B; "
        "margin-left: 8pt; padding-left: 8pt; }\n"
        "a { color: #0060DF; text-decoration: underline; }\n"
        "th { background-color: #E5F0FF; color: #004B8D; padding: 8pt; }\n"
        "td { padding: 8pt; border-bottom: 1px solid #D8D8DC; }\n"
        "hr { border: none; border-top: 1px solid #D8D8DC; }\n");
}

// Live-preview CSS uses the active editor theme and accessible color pairs.
static QString mdPreviewCss(const Theme &t)
{
    const Chrome chrome = chromeFor(t);
    QColor codeBg = chrome.code;
    if (contrastRatio(t.fg, codeBg) < 4.5)
        codeBg = t.bg;
    QColor tableBg = chrome.table;
    if (contrastRatio(t.fg, tableBg) < 4.5)
        tableBg = t.bg;
    const QString fg = t.fg.name();
    const QString bg = t.bg.name();
    const QString sec = t.foldFg.name();
    const QString link = chrome.accentText.name();
    const QString code = codeBg.name();
    const QString edge = t.edge.name();
    const QString table = tableBg.name();
    return QStringLiteral(
        "body { font-family: system-ui, sans-serif; font-size: 10.5pt; "
        "line-height: 1.6; color: %1; background-color: %2; }\n"
        "h1 { font-size: 18pt; font-weight: 700; margin-top: 14px; "
        "margin-bottom: 8px; padding-bottom: 4px; border-bottom: 1px solid %6; color: %1; }\n"
        "h2 { font-size: 14pt; font-weight: 700; margin-top: 16px; "
        "margin-bottom: 8px; padding-bottom: 3px; border-bottom: 1px solid %6; color: %1; }\n"
        "h3 { font-size: 11.5pt; font-weight: 700; margin-top: 14px; "
        "margin-bottom: 6px; color: %1; }\n"
        "h4, h5, h6 { font-size: 10.5pt; font-weight: 700; "
        "margin-top: 12px; margin-bottom: 6px; color: %1; }\n"
        "p { margin-top: 0; margin-bottom: 10px; }\n"
        "ul, ol { margin-top: 0; margin-bottom: 10px; padding-left: 22px; }\n"
        "code { font-family: monospace; font-size: 9.5pt; background-color: %5; "
        "color: %1; }\n"
        "td.codecell { background-color: %5; border: 1px solid %6; padding: 10px; }\n"
        "pre { font-family: monospace; font-size: 9.5pt; background-color: %5; "
        "color: %1; margin: 0; white-space: pre-wrap; }\n"
        "blockquote { color: %3; margin: 0; padding: 0; }\n"
        "a { color: %4; text-decoration: underline; }\n"
        "th { background-color: %7; color: %8; padding: 7px 10px; text-align: left; font-weight: 600; }\n"
        "td { color: %1; padding: 7px 10px; border-bottom: 1px solid %6; }\n"
        "hr { border: none; border-top: 1px solid %6; margin: 16px 0; }\n")
        .arg(fg, bg, sec, link, code, edge, table, fg);
}

static QString plainTextHtml(const QString &text)
{
    return QStringLiteral("<pre>%1</pre>").arg(mdEscape(text));
}

static bool validUtf16Bytes(const QByteArray &payload, bool littleEndian)
{
    if (payload.size() % 2 != 0)
        return false;
    const auto unitAt = [&](int offset) {
        const uchar first = static_cast<uchar>(payload.at(offset));
        const uchar second = static_cast<uchar>(payload.at(offset + 1));
        return static_cast<quint16>(littleEndian
            ? first | (second << 8) : (first << 8) | second);
    };
    for (int i = 0; i < payload.size(); i += 2) {
        const quint16 unit = unitAt(i);
        if (QChar::isHighSurrogate(unit)) {
            if (i + 3 >= payload.size()
                || !QChar::isLowSurrogate(unitAt(i + 2)))
                return false;
            i += 2;
        } else if (QChar::isLowSurrogate(unit)) {
            return false;
        }
    }
    return true;
}

static quint32 utf32UnitAt(const QByteArray &payload, int offset, bool littleEndian)
{
    const auto byteAt = [&](int index) {
        return static_cast<quint32>(static_cast<uchar>(payload.at(offset + index)));
    };
    return littleEndian
        ? byteAt(0) | (byteAt(1) << 8) | (byteAt(2) << 16) | (byteAt(3) << 24)
        : (byteAt(0) << 24) | (byteAt(1) << 16) | (byteAt(2) << 8) | byteAt(3);
}

static bool validUtf32Bytes(const QByteArray &payload, bool littleEndian)
{
    if (payload.size() % 4 != 0)
        return false;
    for (int i = 0; i < payload.size(); i += 4) {
        const quint32 codepoint = utf32UnitAt(payload, i, littleEndian);
        if (codepoint > 0x10ffff || (codepoint >= 0xd800 && codepoint <= 0xdfff))
            return false;
    }
    return true;
}

static double byteZeroRatio(const QByteArray &raw, int offset, int step, int groups)
{
    if (groups <= 0)
        return 0.0;
    int zeroes = 0;
    for (int i = 0; i < groups; ++i)
        if (raw.at(offset + i * step) == '\0')
            ++zeroes;
    return static_cast<double>(zeroes) / groups;
}

static QString decodeTextBytes(QByteArray raw, QString *encoding = nullptr,
                               bool *encodingWarning = nullptr)
{
    if (encodingWarning)
        *encodingWarning = false;
    auto result = [encoding, encodingWarning](const QString &text,
                                              const QString &name,
                                              bool heuristic = false) {
        if (encoding)
            *encoding = name;
        if (encodingWarning)
            *encodingWarning = heuristic || text.contains(QLatin1Char('\0'));
        return text;
    };
    // UTF-32LE starts with the UTF-16LE BOM prefix and must be tested first.
    if (raw.startsWith(QByteArray("\xFF\xFE\x00\x00", 4))) {
        const QByteArray payload = raw.mid(4);
        QStringDecoder decoder(QStringConverter::Utf32LE,
                               QStringConverter::Flag::Stateless);
        const QString text = decoder.decode(payload);
        return !validUtf32Bytes(payload, true) || decoder.hasError()
            ? result(QString::fromLatin1(raw), QStringLiteral("ansi"))
            : result(text, QStringLiteral("utf-32-le"));
    }
    if (raw.startsWith(QByteArray("\x00\x00\xFE\xFF", 4))) {
        const QByteArray payload = raw.mid(4);
        QStringDecoder decoder(QStringConverter::Utf32BE,
                               QStringConverter::Flag::Stateless);
        const QString text = decoder.decode(payload);
        return !validUtf32Bytes(payload, false) || decoder.hasError()
            ? result(QString::fromLatin1(raw), QStringLiteral("ansi"))
            : result(text, QStringLiteral("utf-32-be"));
    }
    if (raw.startsWith("\xFF\xFE")) {
        const QByteArray payload = raw.mid(2);
        QStringDecoder decoder(QStringConverter::Utf16LE,
                               QStringConverter::Flag::Stateless);
        const QString text = decoder.decode(payload);
        return !validUtf16Bytes(payload, true) || decoder.hasError()
            ? result(QString::fromLatin1(raw), QStringLiteral("ansi"))
            : result(text, QStringLiteral("utf-16-le"));
    }
    if (raw.startsWith("\xFE\xFF")) {
        const QByteArray payload = raw.mid(2);
        QStringDecoder decoder(QStringConverter::Utf16BE,
                               QStringConverter::Flag::Stateless);
        const QString text = decoder.decode(payload);
        return !validUtf16Bytes(payload, false) || decoder.hasError()
            ? result(QString::fromLatin1(raw), QStringLiteral("ansi"))
            : result(text, QStringLiteral("utf-16-be"));
    }
    if (raw.startsWith("\xEF\xBB\xBF")) {
        const QByteArray payload = raw.mid(3);
        QStringDecoder decoder(QStringConverter::Utf8,
                               QStringConverter::Flag::Stateless);
        const QString text = decoder.decode(payload);
        return decoder.hasError() ? result(QString::fromLatin1(raw), QStringLiteral("ansi"))
                                  : result(text, QStringLiteral("utf-8-bom"));
    }

    // Conservative NUL-distribution heuristics for common BOM-less Unicode
    // text. Every heuristic result is flagged for a visible user warning and
    // preserves the absence of a BOM when written back.
    if (raw.size() >= 8 && raw.size() % 4 == 0 && raw.contains('\0')) {
        const int groups = raw.size() / 4;
        const double zero0 = byteZeroRatio(raw, 0, 4, groups);
        const double zero1 = byteZeroRatio(raw, 1, 4, groups);
        const double zero2 = byteZeroRatio(raw, 2, 4, groups);
        const double zero3 = byteZeroRatio(raw, 3, 4, groups);
        if (zero3 >= 0.75 && zero2 >= 0.75 && zero1 >= 0.50 && zero0 <= 0.25) {
            QStringDecoder decoder(QStringConverter::Utf32LE,
                                   QStringConverter::Flag::Stateless);
            const QString text = decoder.decode(raw);
            if (validUtf32Bytes(raw, true) && !decoder.hasError()
                && !text.contains(QLatin1Char('\0')))
                return result(text, QStringLiteral("utf-32-le-nobom"), true);
        }
        if (zero0 >= 0.75 && zero1 >= 0.75 && zero2 >= 0.50 && zero3 <= 0.25) {
            QStringDecoder decoder(QStringConverter::Utf32BE,
                                   QStringConverter::Flag::Stateless);
            const QString text = decoder.decode(raw);
            if (validUtf32Bytes(raw, false) && !decoder.hasError()
                && !text.contains(QLatin1Char('\0')))
                return result(text, QStringLiteral("utf-32-be-nobom"), true);
        }
    }
    if (raw.size() >= 4 && raw.size() % 2 == 0 && raw.contains('\0')) {
        const int pairs = raw.size() / 2;
        const double lowZero = byteZeroRatio(raw, 0, 2, pairs);
        const double highZero = byteZeroRatio(raw, 1, 2, pairs);
        if (highZero >= 0.60 && lowZero <= 0.10) {
            QStringDecoder decoder(QStringConverter::Utf16LE,
                                   QStringConverter::Flag::Stateless);
            const QString text = decoder.decode(raw);
            if (validUtf16Bytes(raw, true) && !decoder.hasError()
                && !text.contains(QLatin1Char('\0')))
                return result(text, QStringLiteral("utf-16-le-nobom"), true);
        }
        if (lowZero >= 0.60 && highZero <= 0.10) {
            QStringDecoder decoder(QStringConverter::Utf16BE,
                                   QStringConverter::Flag::Stateless);
            const QString text = decoder.decode(raw);
            if (validUtf16Bytes(raw, false) && !decoder.hasError()
                && !text.contains(QLatin1Char('\0')))
                return result(text, QStringLiteral("utf-16-be-nobom"), true);
        }
    }

    QStringDecoder decoder(QStringConverter::Utf8,
                           QStringConverter::Flag::Stateless);
    const QString text = decoder.decode(raw);
    return decoder.hasError() ? result(QString::fromLatin1(raw), QStringLiteral("ansi"))
                              : result(text, QStringLiteral("utf-8"));
}

// Best-effort reader with a hard memory limit and BOM-aware decoding.
static QString readTextFileBest(const QString &path, QString *errOut = nullptr)
{
    const QFileInfo fi(path);
    if (fi.isDir() || (fi.exists() && !fi.isFile())) {
        if (errOut)
            *errOut = I18n::t(QStringLiteral("Datei ist kein reguläres Dokument."));
        return QString();
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (errOut)
            *errOut = file.errorString();
        return QString();
    }
    if (file.size() > MaxFileBytes) {
        if (errOut)
            *errOut = I18n::t(QStringLiteral("Datei überschreitet das Limit von 64 MiB."));
        return QString();
    }
    const QByteArray raw = file.read(MaxFileBytes + 1);
    if (file.error() != QFileDevice::NoError) {
        if (errOut)
            *errOut = file.errorString();
        return QString();
    }
    if (raw.size() > MaxFileBytes) {
        if (errOut)
            *errOut = I18n::t(QStringLiteral("Datei überschreitet das Limit von 64 MiB."));
        return QString();
    }
    return decodeTextBytes(raw);
}

static bool pathsReferToSameFile(const QString &first, const QString &second)
{
    const QFileInfo a(first);
    const QFileInfo b(second);
    if (a.absoluteFilePath() == b.absoluteFilePath())
        return true;
    const QString canonicalA = a.canonicalFilePath();
    const QString canonicalB = b.canonicalFilePath();
    return !canonicalA.isEmpty() && !canonicalB.isEmpty()
           && canonicalA == canonicalB;
}

static bool writePdfFromHtml(const QString &html, const QString &css,
                             const QString &outPath, QString *errOut)
{
    if (QFileInfo(outPath).isSymLink()) {
        if (errOut)
            *errOut = I18n::t("PDF-Ziel darf kein symbolischer Link sein.");
        return false;
    }
    QSaveFile output(outPath);
    if (!output.open(QIODevice::WriteOnly)) {
        if (errOut)
            *errOut = output.errorString();
        return false;
    }
    {
        QPdfWriter pdf(&output);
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
    }
    if (!output.flush()) {
        if (errOut)
            *errOut = output.errorString();
        output.cancelWriting();
        return false;
    }
    if (!output.commit()) {
        if (errOut)
            *errOut = output.errorString();
        return false;
    }
    if (QFileInfo(outPath).size() <= 0) {
        if (errOut)
            *errOut = I18n::t(QStringLiteral("Ziel-PDF wurde nicht erzeugt."));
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
                          || suffix == QLatin1String("mkd")
                          || suffix == QLatin1String("mdx"));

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
        I18n::instance().reload();
        I18n::instance().setLocale(
            settings.value(QStringLiteral("ui/locale"), QStringLiteral("de")).toString());
        if (!QApplication::style() || QApplication::style()->objectName() != QLatin1String("desktopCheckStyle")) {
            auto *checkStyle = new DesktopCheckStyle(QApplication::style());
            checkStyle->setObjectName(QStringLiteral("desktopCheckStyle"));
            QApplication::setStyle(checkStyle);
        }
        QFont uiFont = QFontDatabase::systemFont(QFontDatabase::GeneralFont);
        if (uiFont.pointSizeF() > 0.0) {
            uiFont.setPointSizeF(qBound(9.0, uiFont.pointSizeF(), 10.5));
        } else {
            uiFont.setPixelSize(13);
        }
        QApplication::setFont(uiFont);
        QApplication::setEffectEnabled(Qt::UI_AnimateMenu, false);
        QApplication::setEffectEnabled(Qt::UI_FadeMenu, false);
        QApplication::setEffectEnabled(Qt::UI_AnimateCombo, false);
        QApplication::setEffectEnabled(Qt::UI_AnimateTooltip, false);
        QApplication::setEffectEnabled(Qt::UI_FadeTooltip, false);
        if (I18n::instance().isRtl())
            setLayoutDirection(Qt::RightToLeft);
        fontSize = qBound(MinFontSize,
                          settings.value(QStringLiteral("view/fontsize"),
                                         DefaultFontSize).toInt(),
                          MaxFontSize);
        font.setPointSize(fontSize);
        flagLineno = settings.value(QStringLiteral("view/lineno"), true).toBool();
        flagWrap   = settings.value(QStringLiteral("view/wrap"), false).toBool();
        flagWs     = settings.value(QStringLiteral("view/whitespace"), false).toBool();
        flagGuides = settings.value(QStringLiteral("view/indentguides"), false).toBool();
        themeKey   = settings.value(QStringLiteral("view/theme"),
                                    QStringLiteral("light")).toString();
        if (themeKey == QLatin1String("dark") || themeKey == QLatin1String("true"))
            themeKey = QStringLiteral("dark");   // migrate old boolean setting
        else
            themeKey = themeByKey(themeKey).key;
        dark       = themeByKey(themeKey).dark;
        setAcceptDrops(true);
        runEnabled = settings.value(QStringLiteral("run/enabled"), false).toBool();
        runContainer = settings.value(QStringLiteral("run/container"), false).toBool();

        setWindowTitle(QStringLiteral("NppLX"));
        setMinimumSize(800, 600);
        resize(1280, 800);

        tabs = new QTabWidget(this);
        tabs->setTabsClosable(false);
        tabs->setMovable(true);
        tabs->setDocumentMode(true);
        tabs->setContentsMargins(0, 0, 0, 0);
        QTabBar *tabBar = tabs->tabBar();
        tabBar->setMinimumHeight(30);
        tabBar->setDrawBase(false);
        tabBar->setExpanding(false);
        tabBar->setElideMode(Qt::ElideRight);
        tabBar->setUsesScrollButtons(true);
        tabBar->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(tabBar, &QTabBar::customContextMenuRequested, this,
                [this, tabBar](const QPoint &pt) { showTabContextMenu(tabBar->tabAt(pt), tabBar->mapToGlobal(pt)); });
        connect(tabs, &QTabWidget::currentChanged, this, [this](int){ onTabChanged(); });
        editorSplitter = new QSplitter(Qt::Horizontal, this);
        editorSplitter->setChildrenCollapsible(false);
        editorSplitter->addWidget(tabs);
        setCentralWidget(editorSplitter);
        fsWatcher = new QFileSystemWatcher(this);
        connect(fsWatcher, &QFileSystemWatcher::fileChanged, this,
                [this](const QString &path) { onExternalFileChanged(path); });

        findTimer = new QTimer(this);
        findTimer->setSingleShot(true);
        findTimer->setInterval(0);
        connect(findTimer, &QTimer::timeout, this,
                [this]{ processFindInFilesChunk(); });
        runTimer = new QTimer(this);
        runTimer->setSingleShot(true);
        runTimer->setInterval(RunTimeoutMs);
        connect(runTimer, &QTimer::timeout, this, [this] {
            statusBar()->showMessage(
                I18n::t(QStringLiteral("Ausführung nach 60 Sekunden beendet (Zeitlimit).")),
                6000);
            stopRun();
        });
        runStopTimer = new QTimer(this);
        runStopTimer->setInterval(25);
        connect(runStopTimer, &QTimer::timeout, this, [this] { pollRunStop(); });

        setDockOptions(dockOptions() | QMainWindow::AllowNestedDocks
                       | QMainWindow::AllowTabbedDocks);
        buildDocks();
        buildMenus();
        menuBar()->setMinimumHeight(28);
        applyDockTheme();
        updateRunVisibility();

        labelPos  = new QLabel(this);
        labelLen  = new QLabel(this);
        labelInfo = new QLabel(this);
        labelPos->setObjectName(QStringLiteral("statusPos"));
        labelLen->setObjectName(QStringLiteral("statusLen"));
        labelInfo->setObjectName(QStringLiteral("statusInfo"));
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
        auto *nextTabPage = new QShortcut(QKeySequence(QStringLiteral("Ctrl+PageDown")), this);
        connect(nextTabPage, &QShortcut::activated, this, [this]{ cycleTab(1); });
        auto *prevTabPage = new QShortcut(QKeySequence(QStringLiteral("Ctrl+PageUp")), this);
        connect(prevTabPage, &QShortcut::activated, this, [this]{ cycleTab(-1); });
    }

    ~MainWindow() override
    {
        if (splitEditor && splitDocPtr) {
            splitEditor->SendScintilla(QsciScintillaBase::SCI_RELEASEDOCUMENT, 0, splitDocPtr);
            splitDocPtr = nullptr;
        }
        // Child widgets can emit signals while the QMainWindow/QObject bases
        // destroy them. Disconnect every child-to-window connection while all
        // derived members are still alive; otherwise visibilityChanged can
        // enter a lambda after the MainWindow subobject has been destroyed.
        const auto children = findChildren<QObject *>();
        for (QObject *child : children)
            child->disconnect(this);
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
    QStringList closedFiles;
    QDockWidget *dockSymbols = nullptr;
    QLineEdit *symbolFilter = nullptr;
    QListWidget *symbolList = nullptr;
    QTimer *symbolTimer = nullptr;
    QAction *actSymbolsDock = nullptr;
    QDockWidget *dockMap = nullptr;
    QWidget *mapWidget = nullptr;
    QAction *actMapDock = nullptr;
    QSplitter *editorSplitter = nullptr;
    QPointer<Editor> splitEditor;
    void *splitDocPtr = nullptr;
    QAction *actSplitView = nullptr;
    QFileSystemWatcher *fsWatcher = nullptr;
    bool macroRecording = false;
    QPointer<Editor> macroEditor;
    struct MacroStep {
        unsigned int msg = 0;
        unsigned long w = 0;
        intptr_t lInt = 0;
        QByteArray l;
        bool hasStr = false;
    };
    QVector<MacroStep> macroSteps;
    QAction *actMacroRecord = nullptr;
    QMenu *recentMenu = nullptr;
    FindReplaceDialog *findDialog = nullptr;
    QDockWidget *dockMd = nullptr;
    QTextBrowser *mdView = nullptr;
    QTimer *mdTimer = nullptr;
    QDockWidget *dockResults = nullptr;
    QTreeWidget *resultsTree = nullptr;
    QLabel *resultsHeader = nullptr;
    QPushButton *findCancelButton = nullptr;
    QTimer *findTimer = nullptr;
    struct FindFilesState {
        std::unique_ptr<QDirIterator> iterator;
        QRegularExpression regex;
        QStringList currentLines;
        QString currentPath;
        QTreeWidgetItem *currentFileItem = nullptr;
        int currentLine = 0;
        int matchCount = 0;
        int fileCount = 0;
        int filesProcessed = 0;
        bool limitReached = false;
        RegexRunResult regexResult = RegexRunResult::Completed;
    };
    std::unique_ptr<FindFilesState> findState;
    QAction *actMdDock = nullptr;
    bool mdDockUserClosed = false;
    QDockWidget *dockOut = nullptr;
    QPlainTextEdit *outView = nullptr;
    QLabel *outHeader = nullptr;
    QProcess *runProc = nullptr;
    std::unique_ptr<QTemporaryDir> runTempDir;
    QTimer *runTimer = nullptr;
    QTimer *runStopTimer = nullptr;
    QElapsedTimer runStopElapsed;
    qint64 runStopPid = 0;
    bool runStopRequested = false;
    bool runStopKillSent = false;
    bool closeAfterRunStop = false;
    bool closeSaveApproved = false;
    QHash<Editor *, QByteArray> closeApprovedHashes;
    bool runUsingContainer = false;
    QString runContainerName;
    QAction *actRun = nullptr;
    QAction *actRunStop = nullptr;
    QAction *runToolbarSeparator = nullptr;
    QToolBar *mainToolBar = nullptr;
    QList<QAction *> toolbarIconActions;
    QAction *actRunEnabled = nullptr;
    QAction *actRunContainer = nullptr;
    QAction *actReadOnly = nullptr;
    QList<QAction *> encodingActions;
    QList<QAction *> eolActions;
    QList<QAction *> languageActions;

    QColor themeBg() const { return themeByKey(themeKey).bg; }
    QColor themeFg() const { return themeByKey(themeKey).fg; }

    // ----------------------------------------------------------------- Access

    Editor *currentEditor() const
    {
        return static_cast<Editor *>(tabs->currentWidget());
    }

    // --------------------------------------------------------- Editor setup

    void updateLineNumberMargin(Editor *ed)
    {
        if (!ed)
            return;
        ed->setMarginLineNumbers(0, flagLineno);
        if (!flagLineno) {
            ed->setMarginWidth(0, 0);
            return;
        }
        const int digits = qMax(2, QString::number(qMax(1, ed->lines())).size());
        const QString sample(digits, QLatin1Char('9'));
        ed->setMarginWidth(0, ed->fontMetrics().horizontalAdvance(sample) + 16);
    }

    void applyMarginColors(Editor *ed)
    {
        if (!ed)
            return;
        const Theme &th = themeByKey(themeKey);
        const Chrome chrome = chromeFor(th);
        const QColor gutterBg = chrome.gutter;
        const QColor foldFg = th.foldFg;
        ed->setFoldMarginColors(gutterBg, gutterBg);
        ed->setMarginsBackgroundColor(gutterBg);
        ed->setMarginsForegroundColor(foldFg);
        if (ed->bmMarker >= 0) {
            ed->SendScintilla(QsciScintillaBase::SCI_MARKERSETBACK,
                              ed->bmMarker, chrome.accent);
            ed->SendScintilla(QsciScintillaBase::SCI_MARKERSETFORE,
                              ed->bmMarker, chrome.accent);
        }
        // Subtle fold tree colors matching the theme (no jarring white boxes in dark mode)
        static const int foldMarkers[] = {
            QsciScintillaBase::SC_MARKNUM_FOLDEROPEN,
            QsciScintillaBase::SC_MARKNUM_FOLDER,
            QsciScintillaBase::SC_MARKNUM_FOLDERSUB,
            QsciScintillaBase::SC_MARKNUM_FOLDERTAIL,
            QsciScintillaBase::SC_MARKNUM_FOLDEREND,
            QsciScintillaBase::SC_MARKNUM_FOLDEROPENMID,
            QsciScintillaBase::SC_MARKNUM_FOLDERMIDTAIL
        };
        for (int fm : foldMarkers) {
            ed->SendScintilla(QsciScintillaBase::SCI_MARKERSETFORE, fm, gutterBg);
            ed->SendScintilla(QsciScintillaBase::SCI_MARKERSETBACK, fm, foldFg);
        }
        ed->SendScintilla(QsciScintillaBase::SCI_STYLESETBACK,
                          QsciScintillaBase::STYLE_INDENTGUIDE, th.bg);
        ed->SendScintilla(QsciScintillaBase::SCI_STYLESETFORE,
                          QsciScintillaBase::STYLE_INDENTGUIDE, th.edge);
        ed->setWhitespaceForegroundColor(foldFg);
        ed->setMatchedBraceBackgroundColor(chrome.selected);
        ed->setMatchedBraceForegroundColor(th.fg);
        ed->setUnmatchedBraceBackgroundColor(th.bg);
        ed->setUnmatchedBraceForegroundColor(roleColor("error", th));
        ed->SendScintilla(QsciScintillaBase::SCI_STYLESETBACK,
                          QsciScintillaBase::STYLE_LINENUMBER, gutterBg);
        ed->SendScintilla(QsciScintillaBase::SCI_STYLESETFORE,
                          QsciScintillaBase::STYLE_LINENUMBER, foldFg);
    }

    void configureEditor(Editor *ed)
    {
        ed->setFont(font);
        updateLineNumberMargin(ed);
        ed->setMarginWidth(1, 14);
        ed->setMarginWidth(2, 10);
        ed->setWrapMode(flagWrap ? QsciScintilla::WrapWord
                                 : QsciScintilla::WrapNone);
        ed->SendScintilla(QsciScintillaBase::SCI_SETVIEWWS, flagWs ? 1 : 0);
        ed->SendScintilla(QsciScintillaBase::SCI_SETINDENTATIONGUIDES,
                          flagGuides ? 3 : 0);
        // Comfortable desktop line rhythm and crisp 2px caret
        ed->SendScintilla(QsciScintillaBase::SCI_SETEXTRAASCENT, 2);
        ed->SendScintilla(QsciScintillaBase::SCI_SETEXTRADESCENT, 2);
        ed->SendScintilla(QsciScintillaBase::SCI_SETCARETWIDTH, 2);
        applyColors(ed);

        connect(ed, &QsciScintilla::linesChanged, this,
                [this, ed]{ updateLineNumberMargin(ed); });
        connect(ed, &QsciScintilla::modificationChanged, this,
                [this](bool){ refreshTabLabels(); updateWindowTitle(); });
        connect(ed, &QsciScintilla::cursorPositionChanged, this,
                [this](int, int){ updateStatus(); });
        connect(ed, &QsciScintilla::textChanged, this, [this, ed]{
            updateStatus();
            if (findDialog)
                findDialog->invalidateRegexCache(ed);
            if (mdTimer)
                mdTimer->start();
            if (dockSymbols && !dockSymbols->isHidden() && symbolTimer)
                symbolTimer->start();
        });
        connect(ed, &QsciScintillaBase::SCN_URIDROPPED, this, [this](const QUrl &url){
            const QString local = url.toLocalFile();
            if (!local.isEmpty())
                openFile(local);
        });
        connect(ed, &QsciScintilla::marginClicked, this,
                [this, ed](int margin, int line, Qt::KeyboardModifiers) {
                    if (margin == 2)
                        toggleBookmarkAt(ed, line);
                });
        connect(ed, &QsciScintillaBase::SCN_MACRORECORD, this,
                [this, ed](unsigned int msg, unsigned long wParam, void *lParam) {
                    if (!macroRecording || macroEditor != ed || macroSteps.size() >= 10000)
                        return;
                    MacroStep ms;
                    ms.msg = msg;
                    ms.w = wParam;
                    if (lParam && (msg == QsciScintillaBase::SCI_REPLACESEL ||
                                   msg == QsciScintillaBase::SCI_INSERTTEXT ||
                                   msg == QsciScintillaBase::SCI_SEARCHNEXT ||
                                   msg == QsciScintillaBase::SCI_SEARCHPREV)) {
                        ms.hasStr = true;
                        ms.l = QByteArray(static_cast<const char *>(lParam));
                    } else if (lParam && (msg == QsciScintillaBase::SCI_ADDTEXT ||
                                          msg == QsciScintillaBase::SCI_APPENDTEXT)) {
                        ms.hasStr = true;
                        ms.l = QByteArray(static_cast<const char *>(lParam),
                                          static_cast<int>(wParam));
                    } else {
                        ms.lInt = reinterpret_cast<intptr_t>(lParam);
                    }
                    macroSteps.append(ms);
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

        ed->setPaper(paper);
        ed->setColor(def);
        ed->setCaretForegroundColor(caret);
        ed->setCaretLineBackgroundColor(caretln);
        ed->setCaretLineVisible(true);
        ed->setSelectionBackgroundColor(selBg);
        ed->setSelectionForegroundColor(selFg);
        ed->setEdgeColor(edge);
        applyLexer(ed, ed->lang, false);
        applyMarginColors(ed);
    }

    void applyLexer(Editor *ed, const QString &lang, bool syncPreview = true)
    {
        ed->lang = lang;
        updateRunVisibility();
        QsciLexer *old = ed->lexer();
        QsciLexer *lex = lang.isEmpty() ? nullptr : makeLexer(lang, ed);
        ed->setLexer(lex);
        if (lex) {
            const Theme &th = themeByKey(themeKey);
            lex->setFont(font);
            lex->setPaper(th.bg, -1);
            lex->setColor(th.fg, -1);
            for (int style = 0; style < 128; ++style) {
                const QString desc = lex->description(style);
                if (desc.isEmpty())
                    continue;
                const std::string role = roleForStyleDescription(desc);
                lex->setColor(roleColor(role, th), style);
                if (role == "comment" || role == "decorator") {
                    QFont sf = font;
                    sf.setItalic(true);
                    lex->setFont(sf, style);
                } else if (role == "keyword"
                           && (desc.contains(QLatin1String("Header"), Qt::CaseInsensitive)
                               || desc.contains(QLatin1String("Strong"), Qt::CaseInsensitive))) {
                    QFont sf = font;
                    sf.setBold(true);
                    lex->setFont(sf, style);
                } else if (role == "type"
                           && desc.contains(QLatin1String("Strong"), Qt::CaseInsensitive)) {
                    QFont sf = font;
                    sf.setBold(true);
                    lex->setFont(sf, style);
                }
            }
        }
        applyMarginColors(ed);
        if (old && old != lex)
            old->deleteLater();
        if (dockSymbols && !dockSymbols->isHidden())
            refreshSymbols();
        updateStatus();
        syncEditorActions();
        if (syncPreview && ed == currentEditor())
            syncMdDock();
    }

    // ----------------------------------------------- Document management

    void installTabCloseButton(Editor *ed, int index)
    {
        auto *button = new QToolButton(tabs->tabBar());
        button->setObjectName(QStringLiteral("tabCloseButton"));
        button->setAutoRaise(true);
        button->setCursor(Qt::PointingHandCursor);
        button->setIcon(tabCloseIcon(themeByKey(themeKey)));
        button->setIconSize(QSize(11, 11));
        button->setToolTip(I18n::t(QStringLiteral("Schließen")));
        button->setAccessibleName(I18n::t(QStringLiteral("Schließen")));
        button->setFixedSize(20, 20);
        button->setFocusPolicy(Qt::NoFocus);
        connect(button, &QToolButton::clicked, this, [this, ed] {
            const int currentIndex = tabs->indexOf(ed);
            if (currentIndex >= 0)
                closeTab(currentIndex);
        });
        tabs->tabBar()->setTabButton(index, QTabBar::RightSide, button);
        button->show();
    }

    void addEditor(Editor *ed, const QString &title)
    {
        editors.append(ed);
        ed->detectEol(ed->text());
        const int index = tabs->addTab(ed, title);
        installTabCloseButton(ed, index);
        tabs->setCurrentIndex(index);
        configureEditor(ed);
        syncEditorActions();
    }

    void newDocument()
    {
        ++newCounter;
        auto *ed = new Editor(this);
        ed->untitledName = I18n::t(QStringLiteral("Neu %1")).arg(newCounter);
        ed->setText(QString());
        ed->setModified(false);
        addEditor(ed, ed->baseName());
        refreshTabLabels();
        updateWindowTitle();
        ed->setFocus();
    }

    void openFilesDialog()
    {
        const QString start = settings.value(QStringLiteral("state/lastdir"),
                                             QDir::homePath()).toString();
        const QStringList paths = QFileDialog::getOpenFileNames(
            this, I18n::t(QStringLiteral("Dateien öffnen")), start);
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
        const QString canonicalPath = QFileInfo(path).canonicalFilePath();
        if (!canonicalPath.isEmpty())
            path = canonicalPath;
        for (Editor *ed : editors) {
            if (!ed->filepath.isEmpty() && pathsReferToSameFile(ed->filepath, path)) {
                tabs->setCurrentWidget(ed);
                return;
            }
        }

        const QFileInfo openFi(path);
        if (openFi.isDir() || (openFi.exists() && !openFi.isFile())) {
            statusBar()->showMessage(
                I18n::t(QStringLiteral("Datei nicht lesbar: %1")).arg(path), 5000);
            return;
        }
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) {
            statusBar()->showMessage(
                I18n::t(QStringLiteral("Datei nicht lesbar: %1")).arg(path), 5000);
            return;
        }
        if (file.size() > MaxFileBytes) {
            statusBar()->showMessage(
                I18n::t(QStringLiteral("Datei zu groß (Limit: 64 MiB): %1")).arg(path), 6000);
            return;
        }
        QByteArray raw = file.read(MaxFileBytes + 1);
        const QFileDevice::FileError readErr = file.error();
        file.close();
        if (readErr != QFileDevice::NoError) {
            statusBar()->showMessage(
                I18n::t(QStringLiteral("Datei nicht lesbar: %1")).arg(path), 5000);
            return;
        }
        if (raw.size() > MaxFileBytes) {
            statusBar()->showMessage(
                I18n::t(QStringLiteral("Datei zu groß (Limit: 64 MiB): %1")).arg(path), 6000);
            return;
        }
        QString encoding;
        bool encodingWarning = false;
        const QString text = decodeTextBytes(raw, &encoding, &encodingWarning);
        auto *ed = new Editor(this);
        ed->encoding = encoding;
        // Bytes direkt via SCI_ADDTEXT laden, damit eingebettete NUL-Bytes nicht abschneiden!
        const QByteArray utf8 = text.toUtf8();
        ed->SendScintilla(QsciScintillaBase::SCI_CLEARALL);
        if (!utf8.isEmpty())
            ed->SendScintilla(QsciScintillaBase::SCI_ADDTEXT,
                              static_cast<uintptr_t>(utf8.size()),
                              utf8.constData());
        ed->SendScintilla(QsciScintillaBase::SCI_EMPTYUNDOBUFFER);
        ed->SendScintilla(QsciScintillaBase::SCI_SETSAVEPOINT);
        ed->setModified(false);
        ed->filepath = path;
        ed->lang = langForPath(path);
        addEditor(ed, ed->baseName());
        refreshTabLabels();
        pushRecent(path);
        if (dockSymbols && !dockSymbols->isHidden())
            refreshSymbols();
        updateStatus();
        if (encodingWarning) {
            auto *warning = new QMessageBox(
                QMessageBox::Warning, I18n::t(QStringLiteral("Codierung")),
                I18n::t(QStringLiteral(
                    "Die Codierung wurde automatisch erkannt oder der Text enthält NUL-Zeichen: %1\n"
                    "Datei: %2\n"
                    "Bitte Inhalt und Codierung vor dem Speichern prüfen."))
                    .arg(Editor::encodingName(encoding), path),
                QMessageBox::Ok, this);
            warning->setAttribute(Qt::WA_DeleteOnClose);
            warning->setWindowModality(Qt::NonModal);
            warning->show();
        }
    }

    void saveCurrent()
    {
        Editor *ed = currentEditor();
        if (ed)
            saveEditor(ed);
    }

    void saveCurrentAs()
    {
        if (Editor *ed = currentEditor())
            saveEditorAs(ed);
    }

    void saveEditorAs(Editor *ed)
    {
        if (!ed)
            return;
        const QString suggested = ed->filepath.isEmpty()
            ? settings.value(QStringLiteral("state/lastdir"),
                             QDir::homePath()).toString()
                + QLatin1Char('/') + ed->baseName()
            : ed->filepath;
        const QString path = QFileDialog::getSaveFileName(
            this, I18n::t(QStringLiteral("Speichern unter")), suggested);
        if (path.isEmpty())
            return;
        if (writeEditor(ed, path)) {
            settings.setValue(QStringLiteral("state/lastdir"),
                              QFileInfo(path).absolutePath());
        }
    }

    void saveEditor(Editor *ed)
    {
        if (!ed)
            return;
        if (ed->filepath.isEmpty())
            saveEditorAs(ed);
        else
            writeEditor(ed);
    }

    void saveAll()
    {
        QList<QPointer<Editor>> snapshot;
        for (Editor *ed : editors)
            snapshot.append(ed);
        for (const QPointer<Editor> &ed : snapshot)
            if (ed && ed->isModified())
                saveEditor(ed.data());
    }

    bool writeEditor(Editor *ed, const QString &targetPath = QString())
    {
        if (!ed)
            return false;
        const QString path = targetPath.isEmpty() ? ed->filepath : targetPath;
        if (path.isEmpty())
            return false;
        if (QFileInfo(path).isSymLink()) {
            statusBar()->showMessage(I18n::t(
                "Speichern abgebrochen: Symbolische Links werden nicht überschrieben."),
                10000);
            return false;
        }

        QByteArray data;
        if (ed->encoding == QLatin1String("ansi")) {
            data = ed->text().toLatin1();
            if (QString::fromLatin1(data) != ed->text()) {
                statusBar()->showMessage(I18n::t(
                    "Speichern abgebrochen: ANSI kann nicht alle Zeichen "
                    "darstellen. Bitte UTF-8 verwenden."), 10000);
                return false;
            }
        } else if (ed->encoding == QLatin1String("utf-16-le")
                   || ed->encoding == QLatin1String("utf-16-be")
                   || ed->encoding == QLatin1String("utf-16-le-nobom")
                   || ed->encoding == QLatin1String("utf-16-be-nobom")) {
            const bool littleEndian = ed->encoding.startsWith(QLatin1String("utf-16-le"));
            QStringEncoder encoder(littleEndian ? QStringConverter::Utf16LE
                                                : QStringConverter::Utf16BE,
                                   QStringConverter::Flag::Stateless);
            data = encoder.encode(ed->text());
            if (encoder.hasError()) {
                statusBar()->showMessage(I18n::t(
                    "Speichern abgebrochen: Text kann nicht als UTF-16 kodiert werden."),
                    10000);
                return false;
            }
            if (!ed->encoding.endsWith(QLatin1String("-nobom")))
                data.prepend(littleEndian ? "\xFF\xFE" : "\xFE\xFF", 2);
        } else if (ed->encoding == QLatin1String("utf-32-le")
                   || ed->encoding == QLatin1String("utf-32-be")
                   || ed->encoding == QLatin1String("utf-32-le-nobom")
                   || ed->encoding == QLatin1String("utf-32-be-nobom")) {
            const bool littleEndian = ed->encoding.startsWith(QLatin1String("utf-32-le"));
            QStringEncoder encoder(littleEndian ? QStringConverter::Utf32LE
                                                : QStringConverter::Utf32BE,
                                   QStringConverter::Flag::Stateless);
            data = encoder.encode(ed->text());
            if (encoder.hasError()) {
                statusBar()->showMessage(I18n::t(
                    "Speichern abgebrochen: Text kann nicht als UTF-32 kodiert werden."),
                    10000);
                return false;
            }
            if (!ed->encoding.endsWith(QLatin1String("-nobom")))
                data.prepend(QByteArray(littleEndian ? "\xFF\xFE\x00\x00"
                                                     : "\x00\x00\xFE\xFF", 4));
        } else {
            data = ed->text().toUtf8();
            if (ed->encoding == QLatin1String("utf-8-bom"))
                data.prepend("\xEF\xBB\xBF", 3);
        }

        QSaveFile file(path);
        if (!file.open(QIODevice::WriteOnly)) {
            statusBar()->showMessage(
                I18n::t(QStringLiteral("Speichern fehlgeschlagen: %1")).arg(file.errorString()),
                10000);
            return false;
        }
        if (file.write(data) != data.size()) {
            const QString error = file.errorString();
            file.cancelWriting();
            statusBar()->showMessage(
                I18n::t(QStringLiteral("Speichern fehlgeschlagen: %1")).arg(error), 10000);
            return false;
        }
        if (!file.commit()) {
            statusBar()->showMessage(
                I18n::t(QStringLiteral("Speichern fehlgeschlagen: %1")).arg(file.errorString()),
                10000);
            return false;
        }

        if (!targetPath.isEmpty()) {
            ed->filepath = QFileInfo(path).absoluteFilePath();
            ed->lang = langForPath(ed->filepath);
            applyLexer(ed, ed->lang);
        }
        ed->setModified(false);
        pushRecent(ed->filepath);
        refreshTabLabels();
        updateWindowTitle();
        statusBar()->showMessage(
            I18n::t(QStringLiteral("Gespeichert: %1")).arg(ed->filepath), 4000);
        return true;
    }

    bool maybeSave(Editor *ed)
    {
        if (!ed || !ed->isModified())
            return true;
        QMessageBox dialog(QMessageBox::Question,
            I18n::t(QStringLiteral("Ungespeicherte Änderungen")),
            I18n::t(QStringLiteral("Möchten Sie die Änderungen an \"%1\" speichern?"))
                .arg(ed->displayTitle()), QMessageBox::NoButton, this);
        QPushButton *saveButton = dialog.addButton(
            I18n::t("Speichern"), QMessageBox::AcceptRole);
        QPushButton *discardButton = dialog.addButton(
            I18n::t("Verwerfen"), QMessageBox::DestructiveRole);
        dialog.addButton(I18n::t("Abbrechen"), QMessageBox::RejectRole);
        dialog.exec();
        if (dialog.clickedButton() == saveButton) {
            saveEditor(ed);
            return !ed->isModified();
        }
        return dialog.clickedButton() == discardButton;
    }

    bool closeTab(int index)
    {
        if (index < 0)
            return true;
        auto *ed = static_cast<Editor *>(tabs->widget(index));
        if (!ed)
            return true;
        if (!maybeSave(ed))
            return false;
        if (!ed->filepath.isEmpty()) {
            closedFiles.removeAll(ed->filepath);
            closedFiles.prepend(ed->filepath);
            while (closedFiles.size() > 20)
                closedFiles.removeLast();
        }
        editors.removeAll(ed);
        if (fsWatcher && !ed->filepath.isEmpty()) {
            bool stillOpen = false;
            for (Editor *other : editors) {
                if (other && !other->filepath.isEmpty() &&
                    pathsReferToSameFile(other->filepath, ed->filepath)) {
                    stillOpen = true;
                    break;
                }
            }
            if (!stillOpen)
                fsWatcher->removePath(ed->filepath);
        }
        QPointer<QWidget> button =
            tabs->tabBar()->tabButton(index, QTabBar::RightSide);
        tabs->removeTab(index);
        if (button)
            button->deleteLater();
        ed->deleteLater();
        if (tabs->count() == 0)
            newDocument();
        else
            onTabChanged();
        return true;
    }

    void reopenClosedTab()
    {
        while (!closedFiles.isEmpty()) {
            const QString path = closedFiles.takeFirst();
            if (!QFileInfo::exists(path))
                continue;
            bool alreadyOpen = false;
            for (Editor *e : editors) {
                if (e && !e->filepath.isEmpty() && pathsReferToSameFile(e->filepath, path)) {
                    alreadyOpen = true;
                    break;
                }
            }
            if (alreadyOpen)
                continue;
            openFile(path);
            return;
        }
        statusBar()->showMessage(
            I18n::t(QStringLiteral("Keine geschlossenen Tabs zum Wiederherstellen.")), 3000);
    }

    // ---- v1.9.0: Multi-Cursor (Alt+D / Ctrl+Shift+L) ----
    void selectNextOccurrence()
    {
        Editor *ed = currentEditor();
        if (!ed)
            return;
        if (!ed->hasSelectedText()) {
            const long pos = ed->SendScintilla(QsciScintillaBase::SCI_GETCURRENTPOS);
            const long ws = ed->SendScintilla(QsciScintillaBase::SCI_WORDSTARTPOSITION,
                                              static_cast<uintptr_t>(pos), 1);
            const long we = ed->SendScintilla(QsciScintillaBase::SCI_WORDENDPOSITION,
                                              static_cast<uintptr_t>(pos), 1);
            if (we > ws) {
                ed->SendScintilla(QsciScintillaBase::SCI_SETSELECTIONSTART, ws);
                ed->SendScintilla(QsciScintillaBase::SCI_SETSELECTIONEND, we);
            }
            return;
        }
        const QByteArray needle = ed->selectedText().toUtf8();
        if (needle.isEmpty())
            return;
        const long docLen = ed->SendScintilla(QsciScintillaBase::SCI_GETLENGTH);
        const long savedFlags = ed->SendScintilla(QsciScintillaBase::SCI_GETSEARCHFLAGS);
        const long savedStart = ed->SendScintilla(QsciScintillaBase::SCI_GETTARGETSTART);
        const long savedEnd = ed->SendScintilla(QsciScintillaBase::SCI_GETTARGETEND);
        const long numSels = ed->SendScintilla(QsciScintillaBase::SCI_GETSELECTIONS);
        auto isSelected = [&](long s, long e) -> bool {
            for (long i = 0; i < numSels; ++i) {
                const long ss = ed->SendScintilla(QsciScintillaBase::SCI_GETSELECTIONNSTART, i);
                const long se = ed->SendScintilla(QsciScintillaBase::SCI_GETSELECTIONNEND, i);
                if (s == ss && e == se)
                    return true;
            }
            return false;
        };
        const long lastEnd = ed->SendScintilla(QsciScintillaBase::SCI_GETSELECTIONEND);
        ed->SendScintilla(QsciScintillaBase::SCI_SETSEARCHFLAGS, 0);
        auto findNextUnselected = [&](long from, long to, long &outStart, long &outEnd) -> bool {
            long cur = from;
            while (cur < to) {
                ed->SendScintilla(QsciScintillaBase::SCI_SETTARGETSTART, cur);
                ed->SendScintilla(QsciScintillaBase::SCI_SETTARGETEND, to);
                const long f = ed->SendScintilla(QsciScintillaBase::SCI_SEARCHINTARGET,
                                                 static_cast<uintptr_t>(needle.size()),
                                                 needle.constData());
                if (f < 0)
                    return false;
                const long fe = ed->SendScintilla(QsciScintillaBase::SCI_GETTARGETEND);
                if (!isSelected(f, fe)) {
                    outStart = f;
                    outEnd = fe;
                    return true;
                }
                cur = qMax(fe, f + 1);
            }
            return false;
        };
        long found = -1, fEnd = -1;
        bool ok = findNextUnselected(lastEnd, docLen, found, fEnd);
        if (!ok)
            ok = findNextUnselected(0, lastEnd, found, fEnd);
        ed->SendScintilla(QsciScintillaBase::SCI_SETSEARCHFLAGS, savedFlags);
        ed->SendScintilla(QsciScintillaBase::SCI_SETTARGETSTART, savedStart);
        ed->SendScintilla(QsciScintillaBase::SCI_SETTARGETEND, savedEnd);
        if (ok) {
            ed->SendScintilla(QsciScintillaBase::SCI_ADDSELECTION, fEnd, found);
            ed->SendScintilla(QsciScintillaBase::SCI_SCROLLCARET);
        } else {
            statusBar()->showMessage(
                I18n::t(QStringLiteral("Alle Vorkommen bereits markiert.")), 2500);
        }
    }

    void selectAllOccurrences()
    {
        Editor *ed = currentEditor();
        if (!ed)
            return;
        if (!ed->hasSelectedText())
            selectNextOccurrence();
        const QByteArray needle = ed->selectedText().toUtf8();
        if (needle.isEmpty())
            return;
        const long docLen = ed->SendScintilla(QsciScintillaBase::SCI_GETLENGTH);
        const long savedFlags = ed->SendScintilla(QsciScintillaBase::SCI_GETSEARCHFLAGS);
        const long savedStart = ed->SendScintilla(QsciScintillaBase::SCI_GETTARGETSTART);
        const long savedEnd = ed->SendScintilla(QsciScintillaBase::SCI_GETTARGETEND);
        ed->SendScintilla(QsciScintillaBase::SCI_SETSEARCHFLAGS, 0);
        long pos = 0;
        int added = 0;
        bool capped = false;
        while (pos < docLen) {
            if (added >= 500) {
                capped = true;
                break;
            }
            ed->SendScintilla(QsciScintillaBase::SCI_SETTARGETSTART, pos);
            ed->SendScintilla(QsciScintillaBase::SCI_SETTARGETEND, docLen);
            const long found = ed->SendScintilla(QsciScintillaBase::SCI_SEARCHINTARGET,
                                                 static_cast<uintptr_t>(needle.size()), needle.constData());
            if (found < 0)
                break;
            const long fEnd = ed->SendScintilla(QsciScintillaBase::SCI_GETTARGETEND);
            if (added == 0)
                ed->SendScintilla(QsciScintillaBase::SCI_SETSELECTION, fEnd, found);
            else
                ed->SendScintilla(QsciScintillaBase::SCI_ADDSELECTION, fEnd, found);
            pos = qMax(fEnd, found + 1);
            ++added;
        }
        ed->SendScintilla(QsciScintillaBase::SCI_SETSEARCHFLAGS, savedFlags);
        ed->SendScintilla(QsciScintillaBase::SCI_SETTARGETSTART, savedStart);
        ed->SendScintilla(QsciScintillaBase::SCI_SETTARGETEND, savedEnd);
        if (added > 0) {
            ed->SendScintilla(QsciScintillaBase::SCI_SCROLLCARET);
            statusBar()->showMessage(
                capped ? I18n::t(QStringLiteral("%1 Vorkommen markiert (Limit erreicht).")).arg(added)
                       : I18n::t(QStringLiteral("%1 Vorkommen markiert.")).arg(added),
                3000);
        }
    }

    // ---- v1.8.0: Code-Faltung ----
    void foldAllLines(bool fold)
    {
        Editor *ed = currentEditor();
        if (!ed)
            return;
        ed->SendScintilla(QsciScintillaBase::SCI_FOLDALL, fold ? 0 : 1);
    }

    // ---- v1.9.0: Entwickler- & Text-Werkzeuge ----
    void applyTextTool(const QString &kind)
    {
        Editor *ed = currentEditor();
        if (!ed)
            return;
        if (kind == QLatin1String("reverse_lines")) {
            if (!ed->isReadOnly()) {
                transformSelectedLines([](QStringList ls) {
                    std::reverse(ls.begin(), ls.end());
                    return ls;
                });
            }
            return;
        }
        if (kind == QLatin1String("sort_len")) {
            if (!ed->isReadOnly()) {
                transformSelectedLines([](QStringList ls) {
                    std::stable_sort(ls.begin(), ls.end(),
                        [](const QString &a, const QString &b) { return a.size() < b.size(); });
                    return ls;
                });
            }
            return;
        }
        const bool hasSel = ed->hasSelectedText();
        const QString src = hasSel ? ed->selectedText() : ed->text();
        if (kind == QLatin1String("sha256")) {
            const QString hex = QString::fromLatin1(
                QCryptographicHash::hash(src.toUtf8(), QCryptographicHash::Sha256).toHex());
            QApplication::clipboard()->setText(hex);
            statusBar()->showMessage(QStringLiteral("SHA-256: %1").arg(hex), 8000);
            return;
        }
        if (ed->isReadOnly())
            return;
        QString dst = src;
        if (kind == QLatin1String("json_pretty") || kind == QLatin1String("json_minify")) {
            QJsonParseError err;
            const QJsonDocument doc = QJsonDocument::fromJson(src.toUtf8(), &err);
            if (err.error != QJsonParseError::NoError) {
                statusBar()->showMessage(
                    I18n::t(QStringLiteral("Ungültiges JSON: %1")).arg(err.errorString()), 5000);
                return;
            }
            dst = QString::fromUtf8(doc.toJson(kind == QLatin1String("json_pretty")
                ? QJsonDocument::Indented : QJsonDocument::Compact));
        } else if (kind == QLatin1String("b64_enc")) {
            dst = QString::fromLatin1(src.toUtf8().toBase64());
        } else if (kind == QLatin1String("b64_dec")) {
            auto res = QByteArray::fromBase64Encoding(
                src.trimmed().toLatin1(), QByteArray::AbortOnBase64DecodingErrors);
            if (!res) {
                statusBar()->showMessage(
                    I18n::t(QStringLiteral("Ungültiges Base64.")), 4000);
                return;
            }
            dst = QString::fromUtf8(res.decoded);
        } else if (kind == QLatin1String("url_enc")) {
            dst = QString::fromLatin1(QUrl::toPercentEncoding(src));
        } else if (kind == QLatin1String("url_dec")) {
            dst = QUrl::fromPercentEncoding(src.toUtf8());
        } else if (kind == QLatin1String("strip_ansi")) {
            static const QRegularExpression ansiRe(
                QStringLiteral("\\x1B(?:\\[[0-?]*[ -/]*[@-~]|\\][^\\x07\\x1B]*(?:\\x07|\\x1B\\\\))"));
            dst.remove(ansiRe);
        }
        if (dst == src)
            return;
        ed->beginUndoAction();
        if (hasSel) {
            ed->replaceSelectedText(dst);
        } else {
            int line = 0, col = 0;
            ed->getCursorPosition(&line, &col);
            const QByteArray utf8 = dst.toUtf8();
            ed->SendScintilla(QsciScintillaBase::SCI_CLEARALL);
            if (!utf8.isEmpty())
                ed->SendScintilla(QsciScintillaBase::SCI_ADDTEXT,
                                  static_cast<uintptr_t>(utf8.size()), utf8.constData());
            ed->setCursorPosition(qMin(line, qMax(0, ed->lines() - 1)), 0);
        }
        ed->endUndoAction();
    }

    // ---- v1.9.0: Dokumente vergleichen (LCS Side-by-Side Diff) ----
    void compareDocumentsDialog()
    {
        if (editors.size() < 2) {
            statusBar()->showMessage(
                I18n::t(QStringLiteral("Mindestens zwei offene Tabs zum Vergleichen erforderlich.")), 4000);
            return;
        }
        QDialog dlg(this);
        dlg.setWindowTitle(I18n::t(QStringLiteral("Dokumente vergleichen")));
        dlg.resize(1040, 660);
        auto *vbox = new QVBoxLayout(&dlg);
        auto *top = new QHBoxLayout;
        auto *cbA = new QComboBox(&dlg);
        auto *cbB = new QComboBox(&dlg);
        for (int i = 0; i < tabs->count(); ++i) {
            const QString t = tabs->tabText(i);
            cbA->addItem(t, i);
            cbB->addItem(t, i);
        }
        cbA->setCurrentIndex(tabs->currentIndex());
        cbB->setCurrentIndex((tabs->currentIndex() + 1) % tabs->count());
        auto *chkEol = new QCheckBox(I18n::t(QStringLiteral("Zeilenenden ignorieren")), &dlg);
        chkEol->setChecked(true);
        auto *btnPrev = new QPushButton(QStringLiteral("↑"), &dlg);
        auto *btnNext = new QPushButton(QStringLiteral("↓"), &dlg);
        btnPrev->setToolTip(I18n::t(QStringLiteral("Vorheriger Unterschied")));
        btnNext->setToolTip(I18n::t(QStringLiteral("Nächster Unterschied")));
        auto *btnRun = new QPushButton(I18n::t(QStringLiteral("Vergleichen")), &dlg);
        auto *lblDiff = new QLabel(&dlg);
        top->addWidget(cbA, 1);
        top->addWidget(cbB, 1);
        top->addWidget(chkEol);
        top->addWidget(btnPrev);
        top->addWidget(btnNext);
        top->addWidget(btnRun);
        top->addWidget(lblDiff);
        vbox->addLayout(top);
        auto *split = new QHBoxLayout;
        auto *viewA = new QPlainTextEdit(&dlg);
        auto *viewB = new QPlainTextEdit(&dlg);
        for (QPlainTextEdit *v : {viewA, viewB}) {
            v->setReadOnly(true);
            v->setLineWrapMode(QPlainTextEdit::NoWrap);
            v->setFont(font);
        }
        split->addWidget(viewA);
        split->addWidget(viewB);
        vbox->addLayout(split, 1);
        bool syncing = false;
        auto syncScroll = [&](QScrollBar *src, QScrollBar *dst) {
            if (syncing)
                return;
            syncing = true;
            dst->setValue(src->value());
            syncing = false;
        };
        QObject::connect(viewA->verticalScrollBar(), &QScrollBar::valueChanged, &dlg,
                         [&]{ syncScroll(viewA->verticalScrollBar(), viewB->verticalScrollBar()); });
        QObject::connect(viewB->verticalScrollBar(), &QScrollBar::valueChanged, &dlg,
                         [&]{ syncScroll(viewB->verticalScrollBar(), viewA->verticalScrollBar()); });
        QObject::connect(viewA->horizontalScrollBar(), &QScrollBar::valueChanged, &dlg,
                         [&]{ syncScroll(viewA->horizontalScrollBar(), viewB->horizontalScrollBar()); });
        QObject::connect(viewB->horizontalScrollBar(), &QScrollBar::valueChanged, &dlg,
                         [&]{ syncScroll(viewB->horizontalScrollBar(), viewA->horizontalScrollBar()); });

        QVector<int> diffRows;
        int curDiffIdx = -1;
        auto runDiff = [&]() {
            diffRows.clear();
            curDiffIdx = -1;
            auto *ea = static_cast<Editor *>(tabs->widget(cbA->currentData().toInt()));
            auto *eb = static_cast<Editor *>(tabs->widget(cbB->currentData().toInt()));
            if (!ea || !eb)
                return;
            auto normLines = [&](const QString &t) {
                QStringList ls = t.split(QLatin1Char('\n'));
                if (chkEol->isChecked()) {
                    for (QString &s : ls)
                        if (s.endsWith(QLatin1Char('\r')))
                            s.chop(1);
                }
                return ls;
            };
            const QStringList la = normLines(ea->text());
            const QStringList lb = normLines(eb->text());
            const int na = la.size();
            const int nb = lb.size();
            int pre = 0;
            while (pre < na && pre < nb && la[pre] == lb[pre])
                ++pre;
            int suf = 0;
            while (suf < (na - pre) && suf < (nb - pre) &&
                   la[na - 1 - suf] == lb[nb - 1 - suf])
                ++suf;
            const int ma = na - pre - suf;
            const int mb = nb - pre - suf;
            QStringList outA, outB;
            QVector<int> tagA, tagB;  // 0=same, 1=del, 2=add, 3=pad
            for (int i = 0; i < pre; ++i) {
                outA << QStringLiteral("%1 | %2").arg(i + 1, 4).arg(la[i]);
                outB << QStringLiteral("%1 | %2").arg(i + 1, 4).arg(lb[i]);
                tagA << 0; tagB << 0;
            }
            int diffs = 0;
            if (static_cast<qint64>(ma) * static_cast<qint64>(mb) <= 4000000LL) {
                // Prefix/suffix-trimmed DP LCS diff
                const int cols = mb + 1;
                QVector<int> dp((ma + 1) * cols, 0);
                for (int i = ma - 1; i >= 0; --i) {
                    for (int j = mb - 1; j >= 0; --j) {
                        if (la[pre + i] == lb[pre + j])
                            dp[i * cols + j] = 1 + dp[(i + 1) * cols + (j + 1)];
                        else
                            dp[i * cols + j] = qMax(dp[(i + 1) * cols + j], dp[i * cols + (j + 1)]);
                    }
                }
                int i = 0, j = 0;
                while (i < ma && j < mb) {
                    if (la[pre + i] == lb[pre + j]) {
                        outA << QStringLiteral("%1 | %2").arg(pre + i + 1, 4).arg(la[pre + i]);
                        outB << QStringLiteral("%1 | %2").arg(pre + j + 1, 4).arg(lb[pre + j]);
                        tagA << 0; tagB << 0;
                        ++i; ++j;
                    } else if (dp[(i + 1) * cols + j] >= dp[i * cols + (j + 1)]) {
                        diffRows << outA.size();
                        outA << QStringLiteral("%1 | %2").arg(pre + i + 1, 4).arg(la[pre + i]);
                        outB << QStringLiteral("     | ");
                        tagA << 1; tagB << 3;
                        ++diffs; ++i;
                    } else {
                        diffRows << outA.size();
                        outA << QStringLiteral("     | ");
                        outB << QStringLiteral("%1 | %2").arg(pre + j + 1, 4).arg(lb[pre + j]);
                        tagA << 3; tagB << 2;
                        ++diffs; ++j;
                    }
                }
                while (i < ma) {
                    diffRows << outA.size();
                    outA << QStringLiteral("%1 | %2").arg(pre + i + 1, 4).arg(la[pre + i]);
                    outB << QStringLiteral("     | ");
                    tagA << 1; tagB << 3;
                    ++diffs; ++i;
                }
                while (j < mb) {
                    diffRows << outA.size();
                    outA << QStringLiteral("     | ");
                    outB << QStringLiteral("%1 | %2").arg(pre + j + 1, 4).arg(lb[pre + j]);
                    tagA << 3; tagB << 2;
                    ++diffs; ++j;
                }
            } else {
                const int m = qMax(ma, mb);
                for (int k = 0; k < m; ++k) {
                    const QString sa = k < ma ? la[pre + k] : QString();
                    const QString sb = k < mb ? lb[pre + k] : QString();
                    if (sa == sb) {
                        outA << QStringLiteral("%1 | %2").arg(pre + k + 1, 4).arg(sa);
                        outB << QStringLiteral("%1 | %2").arg(pre + k + 1, 4).arg(sb);
                        tagA << 0; tagB << 0;
                    } else {
                        diffRows << outA.size();
                        outA << (k < ma ? QStringLiteral("%1 | %2").arg(pre + k + 1, 4).arg(sa) : QStringLiteral("     | "));
                        outB << (k < mb ? QStringLiteral("%1 | %2").arg(pre + k + 1, 4).arg(sb) : QStringLiteral("     | "));
                        tagA << (k < ma ? 1 : 3);
                        tagB << (k < mb ? 2 : 3);
                        ++diffs;
                    }
                }
            }
            for (int k = 0; k < suf; ++k) {
                const int ia = na - suf + k;
                const int ib = nb - suf + k;
                outA << QStringLiteral("%1 | %2").arg(ia + 1, 4).arg(la[ia]);
                outB << QStringLiteral("%1 | %2").arg(ib + 1, 4).arg(lb[ib]);
                tagA << 0; tagB << 0;
            }
            viewA->setPlainText(outA.join(QLatin1Char('\n')));
            viewB->setPlainText(outB.join(QLatin1Char('\n')));
            const Theme &th = themeByKey(themeKey);
            const QColor delBg(th.dark ? QStringLiteral("#4A1E24") : QStringLiteral("#FFE4E6"));
            const QColor addBg(th.dark ? QStringLiteral("#1B3E2B") : QStringLiteral("#DCFCE7"));
            const QColor padBg(th.dark ? QStringLiteral("#252932") : QStringLiteral("#EEF0F4"));
            auto applyShade = [&](QPlainTextEdit *v, const QVector<int> &tags) {
                QList<QTextEdit::ExtraSelection> sels;
                QTextBlock blk = v->document()->firstBlock();
                for (int r = 0; r < tags.size() && blk.isValid(); ++r, blk = blk.next()) {
                    if (tags[r] == 0)
                        continue;
                    QTextEdit::ExtraSelection sel;
                    sel.format.setProperty(QTextFormat::FullWidthSelection, true);
                    sel.format.setBackground(tags[r] == 1 ? delBg : (tags[r] == 2 ? addBg : padBg));
                    sel.cursor = QTextCursor(blk);
                    sels.append(sel);
                }
                v->setExtraSelections(sels);
            };
            applyShade(viewA, tagA);
            applyShade(viewB, tagB);
            lblDiff->setText(I18n::t(QStringLiteral("%1 Unterschiede")).arg(diffs));
        };
        auto jumpDiff = [&](int step) {
            if (diffRows.isEmpty())
                return;
            if (curDiffIdx < 0)
                curDiffIdx = (step > 0) ? 0 : (diffRows.size() - 1);
            else
                curDiffIdx = (curDiffIdx + step + diffRows.size()) % diffRows.size();
            const int row = diffRows[curDiffIdx];
            QTextBlock blk = viewA->document()->findBlockByNumber(row);
            if (blk.isValid()) {
                QTextCursor cur(blk);
                viewA->setTextCursor(cur);
                viewA->centerCursor();
            }
        };
        QObject::connect(btnRun, &QPushButton::clicked, &dlg, runDiff);
        QObject::connect(cbA, QOverload<int>::of(&QComboBox::currentIndexChanged), &dlg, runDiff);
        QObject::connect(cbB, QOverload<int>::of(&QComboBox::currentIndexChanged), &dlg, runDiff);
        QObject::connect(chkEol, &QCheckBox::toggled, &dlg, runDiff);
        QObject::connect(btnNext, &QPushButton::clicked, &dlg, [&]{ jumpDiff(1); });
        QObject::connect(btnPrev, &QPushButton::clicked, &dlg, [&]{ jumpDiff(-1); });
        runDiff();
        dlg.exec();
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
            if (!ed->filepath.isEmpty()) {
                closedFiles.removeAll(ed->filepath);
                closedFiles.prepend(ed->filepath);
                while (closedFiles.size() > 20)
                    closedFiles.removeLast();
            }
            editors.removeAll(ed);
        if (fsWatcher && !ed->filepath.isEmpty()) {
            bool stillOpen = false;
            for (Editor *other : editors) {
                if (other && !other->filepath.isEmpty() &&
                    pathsReferToSameFile(other->filepath, ed->filepath)) {
                    stillOpen = true;
                    break;
                }
            }
            if (!stillOpen)
                fsWatcher->removePath(ed->filepath);
        }
            QPointer<QWidget> button = tabs->tabBar()->tabButton(
                tabs->count() - 1, QTabBar::RightSide);
            tabs->removeTab(tabs->count() - 1);
            if (button)
                button->deleteLater();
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
        if (ed && ed->hasSelectedText()) {
            const QString sel = ed->selectedText();
            if (sel.size() <= 256 && !sel.contains(QLatin1Char('\n'))
                && !sel.contains(QLatin1Char('\r')))
                findDialog->editFind->setText(sel);
        }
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
    RegexRunResult lastSearchResult = RegexRunResult::Completed;

    // Iterate all matches (forward, no wrap). fn(matchStartPos, matchEndPos).
    // Target searches do not move the user's cursor or selection.
    template <typename Fn>
    RegexRunResult forEachMatch(Editor *ed, const QString &pattern, bool re, bool cs,
                                bool word, Fn fn,
                                qint64 timeBudgetMs = RegexTimeBudgetMs,
                                int resultLimit = RegexResultLimit)
    {
        if (!ed || pattern.isEmpty()) {
            lastSearchResult = RegexRunResult::Completed;
            return lastSearchResult;
        }
        timeBudgetMs = qMax<qint64>(0, timeBudgetMs);
        resultLimit = qMax(1, resultLimit);
        if (re) {
            QElapsedTimer clock;
            clock.start();
            const QString text = ed->text();
            const QRegularExpression regex = buildSearchPattern(pattern, cs, true, word);
            const qint64 elapsed = clock.elapsed();
            if (elapsed >= timeBudgetMs) {
                lastSearchResult = RegexRunResult::TimeLimit;
                return lastSearchResult;
            }
            Utf16ByteMapper mapper(text);
            lastSearchResult = forEachRegexMatch(
                regex, text, [&](const QRegularExpressionMatch &match) {
                    const auto positions = mapper.mapMatch(
                        match.capturedStart(), match.capturedLength());
                    fn(positions.first, positions.second);
                }, 0, timeBudgetMs - elapsed, resultLimit);
            return lastSearchResult;
        }

        QElapsedTimer clock;
        clock.start();
        const long oldFlags = ed->SendScintilla(
            QsciScintillaBase::SCI_GETSEARCHFLAGS);
        const long oldTargetStart = ed->SendScintilla(
            QsciScintillaBase::SCI_GETTARGETSTART);
        const long oldTargetEnd = ed->SendScintilla(
            QsciScintillaBase::SCI_GETTARGETEND);
        struct Restore {
            Editor *ed;
            long flags, start, end;
            ~Restore() {
                ed->SendScintilla(QsciScintillaBase::SCI_SETSEARCHFLAGS, flags);
                ed->SendScintilla(QsciScintillaBase::SCI_SETTARGETSTART, start);
                ed->SendScintilla(QsciScintillaBase::SCI_SETTARGETEND, end);
            }
        } restore{ed, oldFlags, oldTargetStart, oldTargetEnd};

        long flags = cs ? QsciScintillaBase::SCFIND_MATCHCASE : 0;
        if (word)
            flags |= QsciScintillaBase::SCFIND_WHOLEWORD;
        ed->SendScintilla(QsciScintillaBase::SCI_SETSEARCHFLAGS, flags);

        const QByteArray needle = pattern.toUtf8();
        const long documentLength = ed->SendScintilla(
            QsciScintillaBase::SCI_GETLENGTH);
        long next = 0;
        long guard = 0;
        int matches = 0;
        while (next >= 0 && next <= documentLength) {
            if (clock.elapsed() > timeBudgetMs) {
                lastSearchResult = RegexRunResult::TimeLimit;
                return lastSearchResult;
            }
            if (matches >= resultLimit || guard++ > documentLength + 1) {
                lastSearchResult = RegexRunResult::LimitReached;
                return lastSearchResult;
            }
            ed->SendScintilla(QsciScintillaBase::SCI_SETTARGETSTART, next);
            ed->SendScintilla(QsciScintillaBase::SCI_SETTARGETEND, documentLength);
            const long found = ed->SendScintilla(
                QsciScintillaBase::SCI_SEARCHINTARGET,
                static_cast<uintptr_t>(needle.size()), needle.constData());
            if (found < 0)
                break;
            const long start = ed->SendScintilla(
                QsciScintillaBase::SCI_GETTARGETSTART);
            const long end = ed->SendScintilla(
                QsciScintillaBase::SCI_GETTARGETEND);
            fn(start, end);
            ++matches;
            if (end > start) {
                next = end;
            } else if (end >= documentLength) {
                break;
            } else {
                next = ed->SendScintilla(
                    QsciScintillaBase::SCI_POSITIONRELATIVE, end, 1L);
                if (next <= end)
                    next = end + 1;
            }
        }
        lastSearchResult = RegexRunResult::Completed;
        return lastSearchResult;
    }

    RegexRunResult highlightMatches(Editor *ed, const QString &pattern, bool re,
                                    bool cs, bool word, bool on,
                                    int *matchCount = nullptr,
                                    qint64 timeBudgetMs = LiveSearchTimeBudgetMs,
                                    int resultLimit = LiveSearchResultLimit)
    {
        if (matchCount)
            *matchCount = 0;
        if (!ed) {
            lastSearchResult = RegexRunResult::Completed;
            return lastSearchResult;
        }
        const long documentBytes = ed->SendScintilla(QsciScintillaBase::SCI_GETLENGTH);
        const bool paintIndicators = on && documentBytes <= LiveIndicatorMaxDocumentBytes;
        const bool hasIndicators = ed->property("_npplxHasIndicators").toBool();
        if (paintIndicators || hasIndicators) {
            ed->SendScintilla(QsciScintillaBase::SCI_SETINDICATORCURRENT,
                              HL_INDICATOR);
            ed->SendScintilla(QsciScintillaBase::SCI_INDICSETSTYLE, HL_INDICATOR,
                              7);  // INDIC_ROUNDBOX
            const Theme &theme = themeByKey(themeKey);
            const Chrome chrome = chromeFor(theme);
            const QColor accent = chrome.accentText;
            ed->SendScintilla(QsciScintillaBase::SCI_INDICSETFORE, HL_INDICATOR,
                              accent);
            ed->SendScintilla(QsciScintillaBase::SCI_INDICSETALPHA, HL_INDICATOR, 70);
            ed->SendScintilla(QsciScintillaBase::SCI_INDICSETOUTLINEALPHA, HL_INDICATOR, 200);
            ed->SendScintilla(QsciScintillaBase::SCI_INDICATORCLEARRANGE, 0, documentBytes);
            ed->setProperty("_npplxHasIndicators", false);
        }
        if (!pattern.isEmpty() && (on || matchCount)) {
            int matches = 0;
            lastSearchResult = forEachMatch(
                ed, pattern, re, cs, word,
                [ed, paintIndicators, &matches](long start, long end) {
                    ++matches;
                    if (paintIndicators && matches <= LiveIndicatorLimit) {
                        ed->SendScintilla(QsciScintillaBase::SCI_INDICATORFILLRANGE,
                                          start, end - start);
                    }
                }, timeBudgetMs, resultLimit);
            if (matchCount)
                *matchCount = matches;
            if (paintIndicators && matches > 0)
                ed->setProperty("_npplxHasIndicators", true);
        } else {
            lastSearchResult = RegexRunResult::Completed;
        }
        return lastSearchResult;
    }

    int countMatches(Editor *ed, const QString &pattern, bool re, bool cs,
                     bool word)
    {
        int n = 0;
        forEachMatch(ed, pattern, re, cs, word, [&n](long, long){ ++n; });
        return n;
    }

    void reportRegexResult(RegexRunResult result,
                           const QRegularExpression &regex)
    {
        if (result == RegexRunResult::Completed)
            return;
        if (result == RegexRunResult::InvalidPattern) {
            statusBar()->showMessage(
                I18n::t(QStringLiteral("Ungültiger regulärer Ausdruck: %1"))
                    .arg(regex.errorString()), 6000);
            return;
        }
        statusBar()->showMessage(
            I18n::t("Suche wegen Zeit- oder Match-Limits gestoppt; Ergebnisse sind unvollständig."),
            6000);
    }

    void gotoLine()
    {
        Editor *ed = currentEditor();
        if (!ed)
            return;
        int line = 0, index = 0;
        ed->getCursorPosition(&line, &index);
        QInputDialog dialog(this);
        dialog.setWindowTitle(I18n::t(QStringLiteral("Gehe zu Zeile")));
        dialog.setLabelText(I18n::t(QStringLiteral("Zeilennummer (1 - %1):"))
                            .arg(ed->lines()));
        dialog.setIntRange(1, qMax(1, ed->lines()));
        dialog.setIntValue(line + 1);
        dialog.setIntStep(1);
        dialog.setOkButtonText(I18n::t("OK"));
        dialog.setCancelButtonText(I18n::t("Abbrechen"));
        if (QLayout *layout = dialog.layout()) {
            layout->setContentsMargins(16, 16, 16, 16);
            layout->setSpacing(8);
        }
        if (dialog.exec() != QDialog::Accepted)
            return;
        const int target = dialog.intValue();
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
            if (ed->lexer())
                applyLexer(ed, ed->lang, false);
            ed->zoomTo(0);
            updateLineNumberMargin(ed);
            applyMarginColors(ed);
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
        for (int index = 0; index < tabs->count(); ++index) {
            QToolButton *button = qobject_cast<QToolButton *>(
                tabs->tabBar()->tabButton(index, QTabBar::RightSide));
            if (button)
                button->setIcon(tabCloseIcon(th));
        }
        for (Editor *ed : editors)
            applyColors(ed);
        applyDockTheme();
        applyToolbarIcons();
        renderMd();
        updateRunVisibility();
        if (dockSymbols && !dockSymbols->isHidden())
            refreshSymbols();
        updateStatus();
    }

    static QPalette paletteFor(const Theme &theme)
    {
        const Chrome c = chromeFor(theme);
        QPalette pal;
        pal.setColor(QPalette::Window, c.window);
        pal.setColor(QPalette::WindowText, c.text);
        pal.setColor(QPalette::Base, c.panel);
        pal.setColor(QPalette::AlternateBase, c.raised);
        pal.setColor(QPalette::Text, c.text);
        pal.setColor(QPalette::Button, c.raised);
        pal.setColor(QPalette::ButtonText, c.text);
        pal.setColor(QPalette::Highlight, c.selected);
        pal.setColor(QPalette::HighlightedText, c.selectedText);
        pal.setColor(QPalette::ToolTipBase, c.panel);
        pal.setColor(QPalette::ToolTipText, c.text);
        pal.setColor(QPalette::PlaceholderText, c.secondary);
        pal.setColor(QPalette::Link, c.accentText);
        pal.setColor(QPalette::LinkVisited, c.accentText);
        pal.setColor(QPalette::Light, c.panel);
        pal.setColor(QPalette::Mid, c.controlBorder);
        pal.setColor(QPalette::Dark, c.secondary);
        pal.setColor(QPalette::Shadow, c.border);
        pal.setColor(QPalette::Disabled, QPalette::WindowText, c.secondary);
        pal.setColor(QPalette::Disabled, QPalette::Text, c.secondary);
        pal.setColor(QPalette::Disabled, QPalette::ButtonText, c.secondary);
        pal.setColor(QPalette::Disabled, QPalette::Highlight, c.raised);
        pal.setColor(QPalette::Disabled, QPalette::HighlightedText, c.secondary);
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
            QAction *empty = recentMenu->addAction(I18n::t(QStringLiteral("(leer)")));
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
                        ? I18n::t(QStringLiteral("Unbenanntes Dokument"))
                        : ed->filepath);
            }
        }
    }

    void syncEditorActions()
    {
        Editor *ed = currentEditor();
        if (actReadOnly) {
            const QSignalBlocker guard(actReadOnly);
            actReadOnly->setChecked(ed && ed->isReadOnly());
        }
        for (QAction *action : encodingActions) {
            const QSignalBlocker guard(action);
            action->setChecked(ed && action->property("encoding").toString()
                                      == ed->encoding);
        }
        for (QAction *action : eolActions) {
            const QSignalBlocker guard(action);
            action->setChecked(ed && action->property("eol").toInt()
                                      == static_cast<int>(ed->eolMode()));
        }
        for (QAction *action : languageActions) {
            const QSignalBlocker guard(action);
            action->setChecked(ed && action->property("lang").toString() == ed->lang);
        }
        if (findDialog && findDialog->isVisible()) {
            findDialog->resetSearchRange();
            findDialog->refreshLiveResults();
        }
    }

    void onTabChanged()
    {
        refreshTabLabels();
        updateWindowTitle();
        if (dockSymbols && !dockSymbols->isHidden())
            refreshSymbols();
        if (splitEditor && splitEditor->isVisible())
            toggleSplitView(true);
        updateStatus();
        syncMdDock();
        updateRunVisibility();
        syncEditorActions();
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
        const long numSels = ed->SendScintilla(QsciScintillaBase::SCI_GETSELECTIONS);
        QString posText = I18n::t(QStringLiteral("Zeile %1, Spalte %2"))
                              .arg(line + 1).arg(index + 1);
        if (numSels > 1)
            posText += QStringLiteral(" (%1×)").arg(numSels);
        if (macroRecording)
            posText += QStringLiteral(" [REC]");
        labelPos->setText(posText);
        const qlonglong length = static_cast<qlonglong>(
            ed->SendScintilla(QsciScintillaBase::SCI_GETLENGTH));
        QString lenText = I18n::t(QStringLiteral("Länge: %1 Bytes | %2 Zl."))
                              .arg(length).arg(qMax(1, ed->lines()));
        if (ed->hasSelectedText()) {
            const int selLen = ed->selectedText().size();
            lenText += QStringLiteral(" (Sel: %1)").arg(selLen);
        }
        labelLen->setText(lenText);
        const QString encoding = Editor::encodingName(ed->encoding);
        QString info = QStringLiteral("%1 | %2 | %3")
            .arg(encoding, Editor::eolName(ed->eolMode()),
                 ed->lang.isEmpty() ? I18n::t(QStringLiteral("Normaltext"))
                                    : ed->lang);
        if (ed->isReadOnly())
            info += QStringLiteral(" | RO");
        labelInfo->setText(info);
        if (mapWidget && mapWidget->isVisible())
            mapWidget->update();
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
        const int activeIdx = settings.value(QStringLiteral("session/active"), -1).toInt();
        if (activeIdx >= 0 && activeIdx < tabs->count())
            tabs->setCurrentIndex(activeIdx);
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
        int savedActive = -1;
        for (int i = 0; i < tabs->count(); ++i) {
            if (auto *ed = static_cast<Editor *>(tabs->widget(i)); ed && !ed->filepath.isEmpty()) {
                if (i == tabs->currentIndex())
                    savedActive = open.size();
                open.append(ed->filepath);
            }
        }
        settings.setValue(QStringLiteral("session/files"), open);
        settings.setValue(QStringLiteral("session/active"), savedActive);
    }

    static QByteArray closeContentHash(const Editor *ed)
    {
        QByteArray content = ed->filepath.toUtf8();
        content.append('\0');
        content.append(ed->text().toUtf8());
        return QCryptographicHash::hash(content, QCryptographicHash::Sha256);
    }

protected:
    void dragEnterEvent(QDragEnterEvent *event) override
    {
        if (event->mimeData() && event->mimeData()->hasUrls())
            event->acceptProposedAction();
    }

    void dropEvent(QDropEvent *event) override
    {
        if (!event->mimeData())
            return;
        for (const QUrl &url : event->mimeData()->urls()) {
            if (url.isLocalFile())
                openFile(url.toLocalFile());
        }
        event->acceptProposedAction();
    }

    void closeEvent(QCloseEvent *event) override
    {
        QList<QPointer<Editor>> snapshot;
        for (Editor *ed : editors)
            snapshot.append(ed);
        for (const QPointer<Editor> &edPtr : snapshot) {
            Editor *ed = edPtr.data();
            if (!ed)
                continue;
            if (closeSaveApproved
                && closeApprovedHashes.value(ed) == closeContentHash(ed))
                continue;
            if (!maybeSave(ed)) {
                closeAfterRunStop = false;
                closeSaveApproved = false;
                closeApprovedHashes.clear();
                event->ignore();
                return;
            }
            closeApprovedHashes.insert(ed, closeContentHash(ed));
        }
        closeSaveApproved = true;
        if (runBusy()) {
            closeAfterRunStop = true;
            stopRun();
            saveSession();
            event->ignore();
            return;
        }
        closeAfterRunStop = false;
        closeSaveApproved = false;
        closeApprovedHashes.clear();
        stopRun();
        findTimer->stop();
        findState.reset();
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

        auto *btnPdf = new QPushButton(QStringLiteral("PDF"));
        btnPdf->setToolTip(I18n::t(QStringLiteral("Als PDF exportieren")));
        btnPdf->setAccessibleName(I18n::t(QStringLiteral("Als PDF exportieren")));
        btnPdf->setMinimumWidth(46);
        btnPdf->setFixedHeight(22);
        btnPdf->setCursor(Qt::PointingHandCursor);
        connect(btnPdf, &QPushButton::clicked, this, [this]{ exportPdf(); });

        mdView = new QTextBrowser(dockBody);
        mdView->setObjectName(QStringLiteral("markdownView"));
        mdView->setMinimumWidth(340);
        mdView->document()->setDocumentMargin(24);
        mdView->setOpenLinks(false);
        mdView->setOpenExternalLinks(false);
        connect(mdView, &QTextBrowser::anchorClicked, this, [this](const QUrl &url) {
            const QString scheme = url.scheme().toLower();
            if (scheme.isEmpty()) {
                if (!url.fragment().isEmpty())
                    mdView->scrollToAnchor(url.fragment());
                else
                    statusBar()->showMessage(
                        I18n::t(QStringLiteral("Relative Dateilinks werden in der Vorschau nicht geöffnet.")),
                        5000);
                return;
            }
            if (scheme == QLatin1String("http") || scheme == QLatin1String("https")
                || scheme == QLatin1String("mailto")) {
                if (!QDesktopServices::openUrl(url))
                    statusBar()->showMessage(
                        I18n::t(QStringLiteral("Link konnte nicht geöffnet werden.")), 5000);
                return;
            }
            statusBar()->showMessage(
                I18n::t(QStringLiteral("Link-Protokoll blockiert: %1")).arg(scheme), 5000);
        });
        vbox->addWidget(mdView);

        dockMd = new QDockWidget(I18n::t(QStringLiteral("Markdown-Ansicht")), this);
        dockMd->setWidget(dockBody);
        dockMd->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea
                                | Qt::BottomDockWidgetArea);
        dockMd->setFeatures(QDockWidget::DockWidgetClosable
                            | QDockWidget::DockWidgetMovable
                            | QDockWidget::DockWidgetFloatable);
        installDockTitleBar(dockMd,
            new QLabel(I18n::t(QStringLiteral("Markdown-Vorschau"))),
            QList<QWidget *>{btnPdf}, themeByKey(themeKey));
        dockMd->setMinimumWidth(320);
        dockMd->hide();
        addDockWidget(Qt::RightDockWidgetArea, dockMd);
        resizeDocks(QList<QDockWidget *>{dockMd}, QList<int>{440}, Qt::Horizontal);
        connect(dockMd, &QDockWidget::visibilityChanged, this, [this](bool on){
            if (!on && dockMd->isHidden())
                mdDockUserClosed = true;
            if (actMdDock) {
                const QSignalBlocker guard(actMdDock);
                actMdDock->setChecked(on);
            }
        });

        auto *resBody = new QWidget(this);
        auto *rvbox = new QVBoxLayout(resBody);
        rvbox->setContentsMargins(0, 0, 0, 0);
        rvbox->setSpacing(0);
        resultsHeader = new QLabel(I18n::t(QStringLiteral("Ergebnisse")));
        findCancelButton = new QPushButton(I18n::t(QStringLiteral("Abbrechen")));
        findCancelButton->hide();
        connect(findCancelButton, &QPushButton::clicked, this,
                [this]{ cancelFindInFiles(); });
        resultsTree = new QTreeWidget(resBody);
        resultsTree->setColumnCount(2);
        resultsTree->setHeaderLabels({I18n::t(QStringLiteral("Fundstelle")),
                                      I18n::t(QStringLiteral("Text"))});
        resultsTree->setRootIsDecorated(true);
        resultsTree->setIndentation(16);
        resultsTree->setAlternatingRowColors(true);
        rvbox->addWidget(resultsTree);

        auto jump = [this](QTreeWidgetItem *item) {
            if (!item)
                return;
            const int lineNo = item->data(0, Qt::UserRole + 1).toInt();
            const int column = item->data(0, Qt::UserRole + 2).toInt();
            const int matchLength = item->data(0, Qt::UserRole + 3).toInt();
            QString path = item->data(0, Qt::UserRole).toString();
            if (path.isEmpty() && item->parent())
                path = item->parent()->data(0, Qt::UserRole).toString();

            Editor *ed = nullptr;
            const qulonglong editorId = item->data(0, Qt::UserRole + 4).toULongLong();
            if (editorId != 0) {
                for (Editor *candidate : editors) {
                    if (candidate && candidate->docId == editorId) {
                        ed = candidate;
                        break;
                    }
                }
            }
            if (ed) {
                tabs->setCurrentWidget(ed);
            } else if (!path.isEmpty()) {
                openFile(path);
                for (Editor *candidate : editors) {
                    if (candidate && !candidate->filepath.isEmpty() &&
                        pathsReferToSameFile(candidate->filepath, path)) {
                        ed = candidate;
                        break;
                    }
                }
            }
            if (!ed) {
                statusBar()->showMessage(I18n::t(QStringLiteral("Datei ist nicht mehr verfügbar.")), 4000);
                return;
            }
            if (lineNo >= 0) {
                const int target = qMin(lineNo, ed->lines() - 1);
                const QString lineText = ed->text(target);
                const int lineLength = codepointDistance(lineText, 0, lineText.size());
                const int charColumn = qBound(0, column, lineLength);
                const int charLength = qBound(0, matchLength,
                                              lineLength - charColumn);
                if (charLength > 0)
                    ed->setSelection(target, charColumn, target,
                                     charColumn + charLength);
                else
                    ed->setCursorPosition(target, charColumn);
                ed->ensureLineVisible(target);
                ed->setFocus();
            }
        };
        connect(resultsTree, &QTreeWidget::itemActivated, this,
                [jump](QTreeWidgetItem *item, int){ jump(item); });

        dockResults = new QDockWidget(I18n::t(QStringLiteral("Suchergebnisse")), this);
        dockResults->setWidget(resBody);
        dockResults->setFeatures(QDockWidget::DockWidgetClosable
                                 | QDockWidget::DockWidgetMovable
                                 | QDockWidget::DockWidgetFloatable);
        installDockTitleBar(dockResults, resultsHeader,
                            QList<QWidget *>{findCancelButton}, themeByKey(themeKey));
        dockResults->setMinimumHeight(140);
        dockResults->hide();
        addDockWidget(Qt::BottomDockWidgetArea, dockResults);

        // -- Run output dock --------------------------------------------------
        auto *outBody = new QWidget(this);
        auto *ovbox = new QVBoxLayout(outBody);
        ovbox->setContentsMargins(0, 0, 0, 0);
        ovbox->setSpacing(0);
        outHeader = new QLabel(I18n::t(QStringLiteral("Ausgabe")));
        auto *btnClear = new QPushButton(I18n::t(QStringLiteral("Leeren")));
        connect(btnClear, &QPushButton::clicked, this, [this]{ if (outView) outView->clear(); });
        auto *btnStop = new QPushButton(I18n::t(QStringLiteral("Stoppen")));
        connect(btnStop, &QPushButton::clicked, this, [this]{ stopRun(); });
        outView = new QPlainTextEdit(outBody);
        outView->setReadOnly(true);
        outView->setFont(font);
        outView->setMaximumBlockCount(20000);
        outView->setPlaceholderText(I18n::t(
            "Hier erscheint die Ausgabe von ausgeführtem Code."));
        ovbox->addWidget(outView);

        dockOut = new QDockWidget(I18n::t(QStringLiteral("Ausgabe")), this);
        dockOut->setWidget(outBody);
        dockOut->setAllowedAreas(Qt::BottomDockWidgetArea | Qt::TopDockWidgetArea);
        dockOut->setFeatures(QDockWidget::DockWidgetClosable
                             | QDockWidget::DockWidgetMovable
                             | QDockWidget::DockWidgetFloatable);
        installDockTitleBar(dockOut, outHeader,
                            QList<QWidget *>{btnClear, btnStop}, themeByKey(themeKey));
        dockOut->setMinimumHeight(140);
        dockOut->hide();
        addDockWidget(Qt::BottomDockWidgetArea, dockOut);

        // -- v1.8.0: Funktionsliste / Symbol-Outline Dock ----------------------
        auto *symBody = new QWidget(this);
        auto *svbox = new QVBoxLayout(symBody);
        svbox->setContentsMargins(0, 0, 0, 0);
        svbox->setSpacing(4);
        symbolFilter = new QLineEdit(symBody);
        symbolFilter->setPlaceholderText(I18n::t(QStringLiteral("Symbole filtern ...")));
        symbolFilter->setClearButtonEnabled(true);
        symbolList = new QListWidget(symBody);
        svbox->addWidget(symbolFilter);
        svbox->addWidget(symbolList, 1);
        auto *symHeader = new QLabel(I18n::t(QStringLiteral("Funktionsliste")));
        dockSymbols = new QDockWidget(I18n::t(QStringLiteral("Funktionsliste")), this);
        dockSymbols->setWidget(symBody);
        dockSymbols->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
        dockSymbols->setFeatures(QDockWidget::DockWidgetClosable
                                 | QDockWidget::DockWidgetMovable
                                 | QDockWidget::DockWidgetFloatable);
        installDockTitleBar(dockSymbols, symHeader, {}, themeByKey(themeKey));
        dockSymbols->setMinimumWidth(220);
        dockSymbols->hide();
        addDockWidget(Qt::RightDockWidgetArea, dockSymbols);

        symbolTimer = new QTimer(this);
        symbolTimer->setSingleShot(true);
        symbolTimer->setInterval(250);
        connect(symbolTimer, &QTimer::timeout, this, [this]{ refreshSymbols(); });
        connect(symbolFilter, &QLineEdit::textChanged, this, [this](const QString &q) {
            if (!symbolList)
                return;
            for (int i = 0; i < symbolList->count(); ++i) {
                QListWidgetItem *it = symbolList->item(i);
                it->setHidden(!q.isEmpty() && !it->text().contains(q, Qt::CaseInsensitive));
            }
        });
        auto jumpSym = [this](QListWidgetItem *it) {
            if (!it)
                return;
            Editor *ed = currentEditor();
            if (!ed)
                return;
            const int line = it->data(Qt::UserRole).toInt();
            if (line >= 0 && line < ed->lines()) {
                ed->setCursorPosition(line, 0);
                ed->ensureLineVisible(line);
                ed->setFocus();
            }
        };
        connect(symbolList, &QListWidget::itemActivated, this, jumpSym);
        connect(symbolList, &QListWidget::itemClicked, this, jumpSym);
        connect(dockSymbols, &QDockWidget::visibilityChanged, this, [this](bool vis) {
            if (actSymbolsDock) {
                const QSignalBlocker b(actSymbolsDock);
                actSymbolsDock->setChecked(vis);
            }
            if (vis)
                refreshSymbols();
        });

        // -- v1.9.0: Dokumentenübersicht (Minimap) Dock ------------------------
        class DocMapWidget : public QWidget {
        public:
            explicit DocMapWidget(MainWindow *w, QWidget *parent = nullptr)
                : QWidget(parent), mw_(w) {
                setMinimumWidth(96);
                setCursor(Qt::PointingHandCursor);
            }
        protected:
            void paintEvent(QPaintEvent *) override {
                QPainter p(this);
                const Theme &th = themeByKey(mw_->themeKey);
                p.fillRect(rect(), th.bg.darker(th.dark ? 112 : 103));
                Editor *ed = mw_->currentEditor();
                if (!ed)
                    return;
                const int total = qMax(1, ed->lines());
                const int h = qMax(1, height());
                const double lineH = qMin(3.0, static_cast<double>(h) / total);
                const long firstVis = ed->SendScintilla(QsciScintillaBase::SCI_GETFIRSTVISIBLELINE);
                const long linesOnScreen = ed->SendScintilla(QsciScintillaBase::SCI_LINESONSCREEN);
                // Viewport highlight
                const int vy = static_cast<int>(firstVis * lineH);
                const int vh = qMax(12, static_cast<int>(linesOnScreen * lineH));
                QColor vp = th.selBg;
                vp.setAlpha(th.dark ? 80 : 60);
                p.fillRect(0, vy, width(), vh, vp);
                p.setPen(QPen(th.caret, 1));
                p.drawRect(0, vy, width() - 1, qMax(1, vh - 1));
                // Compact indent-aware line bars
                QColor barCol = th.fg;
                barCol.setAlpha(125);
                QColor bmCol = chromeFor(th).accent;
                const int step = qMax(1, static_cast<int>(total / qMax(1, h / 2)));
                const unsigned int bmMask = (ed->bmMarker >= 0) ? (1u << ed->bmMarker) : 0u;
                for (int ln = 0; ln < total; ln += step) {
                    const int y = static_cast<int>(ln * lineH);
                    if (y >= h)
                        break;
                    if (bmMask && (ed->markersAtLine(ln) & bmMask))
                        p.fillRect(0, y, 4, qMax(2, static_cast<int>(lineH)), bmCol);
                    const QString txt = ed->text(ln);
                    int indent = 0;
                    while (indent < txt.size() && (txt[indent] == QLatin1Char(' ') || txt[indent] == QLatin1Char('\t')))
                        ++indent;
                    const int len = txt.trimmed().size();
                    if (len > 0) {
                        const int x = qMin(width() - 6, 5 + indent);
                        const int w = qMin(width() - x - 2, qMax(4, len));
                        p.fillRect(x, y, w, qMax(1, static_cast<int>(lineH * 0.7)), barCol);
                    }
                }
            }
            void mousePressEvent(QMouseEvent *ev) override { jumpToY(ev->position().y()); }
            void mouseMoveEvent(QMouseEvent *ev) override {
                if (ev->buttons() & Qt::LeftButton)
                    jumpToY(ev->position().y());
            }
        private:
            void jumpToY(double y) {
                Editor *ed = mw_->currentEditor();
                if (!ed || height() <= 0)
                    return;
                const int total = qMax(1, ed->lines());
                const double lineH = qMin(3.0, static_cast<double>(height()) / total);
                const int target = qBound(0, static_cast<int>(y / qMax(0.1, lineH)), total - 1);
                const long linesOnScreen = ed->SendScintilla(QsciScintillaBase::SCI_LINESONSCREEN);
                ed->SendScintilla(QsciScintillaBase::SCI_SETFIRSTVISIBLELINE,
                                  qMax(0L, static_cast<long>(target) - linesOnScreen / 2));
                update();
            }
            MainWindow *mw_;
        };
        auto *mapHeader = new QLabel(I18n::t(QStringLiteral("Dokumentenübersicht")));
        mapWidget = new DocMapWidget(this);
        dockMap = new QDockWidget(I18n::t(QStringLiteral("Dokumentenübersicht")), this);
        dockMap->setWidget(mapWidget);
        dockMap->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
        dockMap->setFeatures(QDockWidget::DockWidgetClosable
                             | QDockWidget::DockWidgetMovable
                             | QDockWidget::DockWidgetFloatable);
        installDockTitleBar(dockMap, mapHeader, {}, themeByKey(themeKey));
        dockMap->setMinimumWidth(110);
        dockMap->hide();
        addDockWidget(Qt::RightDockWidgetArea, dockMap);
        connect(dockMap, &QDockWidget::visibilityChanged, this, [this](bool vis) {
            if (actMapDock) {
                const QSignalBlocker b(actMapDock);
                actMapDock->setChecked(vis);
            }
            if (vis && mapWidget)
                mapWidget->update();
        });
    }

    void refreshSymbols()
    {
        if (!symbolList || !dockSymbols || dockSymbols->isHidden())
            return;
        symbolList->clear();
        Editor *ed = currentEditor();
        if (!ed)
            return;
        const QString lang = ed->lang;
        static const QRegularExpression mdRe(QStringLiteral("^\\s{0,3}(#{1,6})\\s+(.+)$"));
        static const QRegularExpression pyRe(QStringLiteral("^\\s*(?:async\\s+)?(def|class)\\s+([A-Za-z_][A-Za-z0-9_]*)"));
        static const QRegularExpression jsRe(QStringLiteral("^\\s*(?:export\\s+)?(?:async\\s+)?(?:(function|class)\\s+([A-Za-z_$][A-Za-z0-9_$]*)|(?:const|let|var)\\s+([A-Za-z_$][A-Za-z0-9_$]*)\\s*=\\s*(?:async\\s*)?(?:\\([^)]*\\)|[A-Za-z_$][A-Za-z0-9_$]*)\\s*=>)"));
        static const QRegularExpression rsRe(QStringLiteral("^\\s*(?:pub(?:\\([^)]*\\))?\\s+)?(?:async\\s+)?(fn|struct|enum|trait|impl)\\s+([A-Za-z_][A-Za-z0-9_]*)"));
        static const QRegularExpression goRe(QStringLiteral("^\\s*(func|type)\\s+(?:\\([^)]*\\)\\s*)?([A-Za-z_][A-Za-z0-9_]*)"));
        static const QRegularExpression cRe(QStringLiteral("(*LIMIT_MATCH=50000)^\\s*(?:(?:enum\\s+class|class|struct|enum|namespace)\\s+([A-Za-z_][A-Za-z0-9_]*)|(?:[A-Za-z_][A-Za-z0-9_:<>*&]*\\s+){1,4}([A-Za-z_][A-Za-z0-9_]*)\\s*\\([^;]{0,200}\\)\\s*(?:const\\s*)?(?:\\{|$))"));
        static const QRegularExpression iniRe(QStringLiteral("^\\s*\\[([^\\]]+)\\]"));
        static const QRegularExpression jsonRe(QStringLiteral("^\\s{0,4}\"([^\"]+)\"\\s*:"));
        static const QRegularExpression shRe(QStringLiteral("^\\s*(?:function\\s+)?([A-Za-z_][A-Za-z0-9_]*)\\s*\\(\\s*\\)"));
        static const QRegularExpression sqlRe(QStringLiteral("^\\s*CREATE\\s+(?:OR\\s+REPLACE\\s+)?(?:TABLE|VIEW|FUNCTION|PROCEDURE|INDEX)\\s+([A-Za-z_][A-Za-z0-9_.]*)"), QRegularExpression::CaseInsensitiveOption);
        static const QRegularExpression yamlRe(QStringLiteral("^([A-Za-z_][A-Za-z0-9_-]*)\\s*:"));

        const QString filter = symbolFilter ? symbolFilter->text() : QString();
        const QStringList lines = ed->text().split(QLatin1Char('\n'));
        int added = 0;
        const bool isCFamily = (lang == QLatin1String("C") || lang == QLatin1String("C++") ||
                                lang == QLatin1String("C#") || lang == QLatin1String("Java") ||
                                lang == QLatin1String("Objective-C") || lang == QLatin1String("PHP"));
        for (int i = 0; i < lines.size() && added < 500; ++i) {
            QString ln = lines.at(i);
            if (ln.endsWith(QLatin1Char('\r')))
                ln.chop(1);
            QString label;
            QRegularExpressionMatch m;
            if (lang == QLatin1String("Markdown")) {
                if ((m = mdRe.match(ln)).hasMatch())
                    label = QStringLiteral("%1 %2").arg(m.captured(1), m.captured(2).trimmed());
            } else if (lang == QLatin1String("Python")) {
                if ((m = pyRe.match(ln)).hasMatch())
                    label = QStringLiteral("%1 %2").arg(m.captured(1), m.captured(2));
            } else if (lang == QLatin1String("JavaScript") || lang == QLatin1String("TypeScript")) {
                if ((m = jsRe.match(ln)).hasMatch())
                    label = !m.captured(2).isEmpty()
                        ? QStringLiteral("%1 %2").arg(m.captured(1), m.captured(2))
                        : m.captured(3);
            } else if (lang == QLatin1String("Rust")) {
                if ((m = rsRe.match(ln)).hasMatch())
                    label = QStringLiteral("%1 %2").arg(m.captured(1), m.captured(2));
            } else if (lang == QLatin1String("Go")) {
                if ((m = goRe.match(ln)).hasMatch())
                    label = QStringLiteral("%1 %2").arg(m.captured(1), m.captured(2));
            } else if (lang == QLatin1String("JSON") || lang == QLatin1String("JSON5")) {
                if ((m = jsonRe.match(ln)).hasMatch())
                    label = m.captured(1);
            } else if (lang == QLatin1String("INI") || lang == QLatin1String("TOML")) {
                if ((m = iniRe.match(ln)).hasMatch())
                    label = QStringLiteral("[%1]").arg(m.captured(1));
            } else if (lang == QLatin1String("Bash") || lang == QLatin1String("Shell")) {
                if ((m = shRe.match(ln)).hasMatch())
                    label = m.captured(1);
            } else if (lang == QLatin1String("SQL")) {
                if ((m = sqlRe.match(ln)).hasMatch())
                    label = m.captured(1);
            } else if (lang == QLatin1String("YAML")) {
                if ((m = yamlRe.match(ln)).hasMatch())
                    label = m.captured(1);
            } else if (isCFamily) {
                if ((m = cRe.match(ln)).hasMatch()) {
                    const QString name = !m.captured(1).isEmpty() ? m.captured(1) : m.captured(2);
                    if (name != QLatin1String("if") && name != QLatin1String("for") &&
                        name != QLatin1String("while") && name != QLatin1String("switch") &&
                        name != QLatin1String("catch") && name != QLatin1String("return"))
                        label = name;
                }
            }
            if (!label.isEmpty()) {
                auto *it = new QListWidgetItem(
                    QStringLiteral("%1  (:%2)").arg(label).arg(i + 1), symbolList);
                it->setData(Qt::UserRole, i);
                if (!filter.isEmpty() && !it->text().contains(filter, Qt::CaseInsensitive))
                    it->setHidden(true);
                ++added;
            }
        }
    }

    void toggleMacroRecord()
    {
        if (!macroRecording) {
            Editor *ed = currentEditor();
            if (!ed)
                return;
            macroSteps.clear();
            macroRecording = true;
            macroEditor = ed;
            ed->SendScintilla(QsciScintillaBase::SCI_STARTRECORD);
            if (actMacroRecord)
                actMacroRecord->setText(I18n::t(QStringLiteral("Aufnahme stoppen")));
            statusBar()->showMessage(I18n::t(QStringLiteral("[REC] Makro-Aufnahme läuft ...")));
        } else {
            macroRecording = false;
            if (macroEditor)
                macroEditor->SendScintilla(QsciScintillaBase::SCI_STOPRECORD);
            macroEditor.clear();
            if (actMacroRecord)
                actMacroRecord->setText(I18n::t(QStringLiteral("Aufnahme starten")));
            statusBar()->showMessage(
                I18n::t(QStringLiteral("Makro gespeichert (%1 Schritte).")).arg(macroSteps.size()), 4000);
        }
    }

    void playMacro(int times = 1)
    {
        Editor *ed = currentEditor();
        if (!ed || ed->isReadOnly())
            return;
        if (macroRecording)
            toggleMacroRecord();
        if (macroSteps.isEmpty()) {
            statusBar()->showMessage(I18n::t(QStringLiteral("Kein Makro aufgezeichnet.")), 3000);
            return;
        }
        const int maxReps = qMax(1, qMin(times, 200000 / qMax(1, macroSteps.size())));
        ed->beginUndoAction();
        for (int r = 0; r < maxReps; ++r) {
            for (const MacroStep &st : macroSteps) {
                if (st.hasStr)
                    ed->SendScintilla(st.msg, st.w, st.l.constData());
                else
                    ed->SendScintilla(st.msg, st.w, static_cast<long>(st.lInt));
            }
        }
        ed->endUndoAction();
    }

    void reloadCurrentFile()
    {
        Editor *ed = currentEditor();
        if (!ed || ed->filepath.isEmpty())
            return;
        if (ed->isModified()) {
            const auto btn = QMessageBox::question(
                this, I18n::t(QStringLiteral("Neu laden")),
                I18n::t(QStringLiteral("Ungespeicherte Änderungen verwerfen und Datei neu laden?")),
                QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Cancel);
            if (btn != QMessageBox::Discard)
                return;
        }
        QString err;
        const QString text = readTextFileBest(ed->filepath, &err);
        if (!err.isEmpty()) {
            statusBar()->showMessage(
                I18n::t(QStringLiteral("Datei nicht lesbar: %1")).arg(err), 5000);
            return;
        }
        int line = 0, col = 0;
        ed->getCursorPosition(&line, &col);
        const long firstLine = ed->SendScintilla(QsciScintillaBase::SCI_GETFIRSTVISIBLELINE);
        const bool wasRo = ed->isReadOnly();
        if (wasRo)
            ed->setReadOnly(false);
        const QByteArray utf8 = text.toUtf8();
        ed->SendScintilla(QsciScintillaBase::SCI_CLEARALL);
        if (!utf8.isEmpty())
            ed->SendScintilla(QsciScintillaBase::SCI_ADDTEXT,
                              static_cast<uintptr_t>(utf8.size()), utf8.constData());
        ed->SendScintilla(QsciScintillaBase::SCI_EMPTYUNDOBUFFER);
        ed->SendScintilla(QsciScintillaBase::SCI_SETSAVEPOINT);
        ed->setModified(false);
        if (wasRo)
            ed->setReadOnly(true);
        ed->detectEol(text);
        const int targetLine = qMin(line, qMax(0, ed->lines() - 1));
        ed->setCursorPosition(targetLine, qMin(col, ed->lineLength(targetLine)));
        ed->SendScintilla(QsciScintillaBase::SCI_SETFIRSTVISIBLELINE, firstLine);
        syncEditorActions();
        updateStatus();
        if (dockSymbols && !dockSymbols->isHidden())
            refreshSymbols();
    }

    void applyToolbarIcons()
    {
        if (!mainToolBar)
            return;
        const Theme &theme = themeByKey(themeKey);
        for (QAction *action : toolbarIconActions) {
            const QString key = action->shortcut().toString(QKeySequence::PortableText);
            if (!key.isEmpty() && !action->toolTip().contains(key)) {
                const QString tooltip = action->text()
                    + QStringLiteral(" (%1)").arg(key);
                action->setToolTip(tooltip);
                action->setStatusTip(tooltip);
            }
            const int value = action->property("toolbarIcon").toInt();
            action->setIcon(toolbarIcon(static_cast<ToolbarIcon>(value), theme));
        }
    }

    // Push the current theme into the dock widgets that render rich text
    // (QTextBrowser viewport ignores app-level background in some Qt builds,
    // so set widget stylesheet + palette explicitly -> text always readable).
    void applyDockTheme()
    {
        if (mdView) {
            const Theme &t = themeByKey(themeKey);
            const Chrome c = chromeFor(t);
            mdView->setStyleSheet(QStringLiteral(
                "QTextBrowser { background-color: %1; color: %2; "
                "border: none; padding: 0; "
                "selection-background-color: %3; selection-color: %4; }")
                .arg(t.bg.name(), t.fg.name(), c.selected.name(),
                     c.selectedText.name()));
            // QTextBrowser paints its viewport, so set palette + autoFill there.
            for (QWidget *w : {static_cast<QWidget *>(mdView),
                               mdView->viewport()}) {
                QPalette p = w->palette();
                p.setColor(QPalette::Base, t.bg);
                p.setColor(QPalette::Text, t.fg);
                p.setColor(QPalette::Window, t.bg);
                p.setColor(QPalette::WindowText, t.fg);
                p.setColor(QPalette::Highlight, c.selected);
                p.setColor(QPalette::HighlightedText, c.selectedText);
                w->setPalette(p);
                w->setAutoFillBackground(true);
            }
        }
        const Theme &dockTheme = themeByKey(themeKey);
        for (QToolButton *button : findChildren<QToolButton *>(QStringLiteral("dockTitleButton"))) {
            const bool isClose = button->property("dockRole").toString() == QLatin1String("close");
            QDockWidget *dock = qobject_cast<QDockWidget *>(button->parentWidget() ? button->parentWidget()->parentWidget() : nullptr);
            button->setIcon(dockControlIcon(isClose, dock && dock->isFloating(), dockTheme));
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
        if (runToolbarSeparator) runToolbarSeparator->setVisible(runnable);
    }

    void renderMd()
    {
        if (!mdView || dockMd->isHidden())
            return;
        Editor *ed = currentEditor();
        QTextDocument *document = mdView->document();
        document->setDocumentMargin(24);
        document->setDefaultStyleSheet(mdPreviewCss(themeByKey(themeKey)));
        if (!ed || ed->lang != QLatin1String("Markdown")) {
            mdView->setPlainText(I18n::t(
                "Die Markdown-Vorschau rendert das aktive Markdown-Dokument live mit.\n\n"
                "Markdown erkennen: Datei mit Endung .md öffnen oder Sprache per Ansicht setzen."));
            return;
        }
        const long byteCount = ed->SendScintilla(QsciScintillaBase::SCI_GETLENGTH);
        if (byteCount < 0 || byteCount > MaxMarkdownRenderBytes) {
            mdView->setPlainText(I18n::t(
                "Markdown-Vorschau überspringt Dateien über 16 KiB. "
                "Der Editor bleibt weiter bedienbar."));
            return;
        }
        const QString markdown = ed->text();
        if (markdown.trimmed().isEmpty()) {
            mdView->setPlainText(I18n::t(
                "Das Markdown-Dokument ist noch leer. Beginne links mit dem Schreiben; "
                "die Vorschau erscheint hier automatisch."));
            return;
        }
        const int savedScroll = mdView->verticalScrollBar()
            ? mdView->verticalScrollBar()->value() : 0;
        mdView->setHtml(markdownToHtml(markdown));
        if (mdView->verticalScrollBar())
            mdView->verticalScrollBar()->setValue(savedScroll);
    }

    void syncMdDock()
    {
        if (!dockMd)
            return;
        Editor *ed = currentEditor();
        const bool isMd = ed && ed->lang == QLatin1String("Markdown");
        if (isMd && dockMd->isHidden() && !mdDockUserClosed) {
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
                                 ? I18n::t(QStringLiteral("Ausgabe"))
                                 : QFileInfo(ed->filepath).completeBaseName();
        const QString dir = ed->filepath.isEmpty()
                                ? settings.value(QStringLiteral("state/lastdir"),
                                                 QDir::homePath()).toString()
                                : QFileInfo(ed->filepath).absolutePath();
        const QString start = dir + QLatin1Char('/') + base + QStringLiteral(".pdf");
        QString out = QFileDialog::getSaveFileName(
            this, I18n::t(QStringLiteral("Als PDF exportieren")), start,
            QStringLiteral("PDF (*.pdf)"));
        if (out.isEmpty())
            return;
        if (QFileInfo(out).suffix().isEmpty())
            out += QStringLiteral(".pdf");
        settings.setValue(QStringLiteral("state/lastdir"),
                          QFileInfo(out).absolutePath());
        exportEditorToPdf(ed, out);
    }

    void exportEditorToPdf(Editor *ed, const QString &outPath)
    {
        if (!ed->filepath.isEmpty() && pathsReferToSameFile(ed->filepath, outPath)) {
            QMessageBox::warning(
                this, I18n::t(QStringLiteral("PDF-Export")),
                I18n::t("Eingabe und Ausgabe dürfen nicht identisch sein."));
            return;
        }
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
                I18n::t(QStringLiteral("PDF exportiert: %1")).arg(outPath), 5000);
        else
            QMessageBox::warning(
                this, I18n::t(QStringLiteral("PDF-Export")),
                I18n::t(QStringLiteral("Export fehlgeschlagen: %1")).arg(err));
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
                I18n::t(QStringLiteral("Kein Suchbegriff eingegeben.")), 4000);
            return;
        }

        cancelFindInFiles();
        resultsTree->clear();
        auto *rootItem = new QTreeWidgetItem(resultsTree);
        rootItem->setText(0, I18n::t(QStringLiteral("Dokument")));
        rootItem->setToolTip(0, ed->filepath.isEmpty()
                                    ? I18n::t(QStringLiteral("Unbenannt"))
                                    : ed->filepath);
        rootItem->setData(0, Qt::UserRole, QString());
        rootItem->setData(0, Qt::UserRole + 1, -1);

        const QRegularExpression re = buildSearchPattern(
            needle, findDialog->checkCase->isChecked(),
            findDialog->checkRegex->isChecked(),
            findDialog->checkWord->isChecked());
        if (!re.isValid()) {
            statusBar()->showMessage(
                I18n::t(QStringLiteral("Ungültiger regulärer Ausdruck: %1"))
                    .arg(re.errorString()), 6000);
            return;
        }
        const QString text = ed->text();
        QVector<int> lineStarts = {0};
        for (int i = 0; i < text.size(); ++i)
            if (text.at(i) == QLatin1Char('\n'))
                lineStarts.append(i + 1);
        int matches = 0;
        const RegexRunResult searchResult = forEachRegexMatch(
            re, text, [&](const QRegularExpressionMatch &match) {
                const int start = match.capturedStart();
                const auto nextLine = std::upper_bound(
                    lineStarts.constBegin(), lineStarts.constEnd(), start);
                const int line = static_cast<int>(nextLine - lineStarts.constBegin()) - 1;
                const int lineStart = lineStarts.at(line);
                const int lineEnd = line + 1 < lineStarts.size()
                    ? lineStarts.at(line + 1) - 1 : text.size();
                const int column = codepointDistance(text, lineStart, start);
                const int length = codepointDistance(
                    text, start, start + match.capturedLength());
                auto *item = new QTreeWidgetItem(rootItem);
                item->setText(0, I18n::t(QStringLiteral("Zeile %1, Spalte %2"))
                                  .arg(line + 1).arg(column + 1));
                item->setText(1, searchPreviewText(
                    text, lineStart, lineEnd, start, match.capturedLength()));
                item->setData(0, Qt::UserRole, QString());
                item->setData(0, Qt::UserRole + 1, line);
                item->setData(0, Qt::UserRole + 2, column);
                item->setData(0, Qt::UserRole + 3, length);
                item->setData(0, Qt::UserRole + 4,
                              static_cast<qulonglong>(ed->docId));
                ++matches;
            }, 0, RegexTimeBudgetMs, 1000);
        rootItem->setExpanded(true);
        if (dockResults->isHidden())
            dockResults->show();
        resultsHeader->setText(
            I18n::t(QStringLiteral("Alle suchen: %1 Treffer im Dokument")).arg(matches));
        statusBar()->showMessage(
            I18n::t(QStringLiteral("%1 Treffer im Dokument.")).arg(matches), 5000);
        if (searchResult == RegexRunResult::LimitReached && matches >= 1000) {
            statusBar()->showMessage(
                I18n::t(QStringLiteral("Trefferlimit %1 erreicht")).arg(matches), 6000);
        } else {
            reportRegexResult(searchResult, re);
        }
    }

    void findInFiles()
    {
        QDialog dialog(this);
        dialog.setWindowTitle(I18n::t(QStringLiteral("In Dateien suchen")));
        dialog.setModal(true);
        dialog.setMinimumWidth(640);
        auto *grid = new QGridLayout(&dialog);
        grid->setContentsMargins(16, 16, 16, 16);
        grid->setSpacing(8);

        auto *editPattern = new QLineEdit(&dialog);
        editPattern->setPlaceholderText(I18n::t(QStringLiteral("Suchen nach")));
        if (findDialog && !findDialog->editFind->text().isEmpty())
            editPattern->setText(findDialog->editFind->text());
        else if (Editor *ed = currentEditor(); ed && ed->hasSelectedText())
            editPattern->setText(ed->selectedText());

        auto *editDir = new QLineEdit(&dialog);
        editDir->setText(settings.value(QStringLiteral("state/lastdir"),
                                        QDir::homePath()).toString());
        auto *btnBrowse = new QPushButton(I18n::t(QStringLiteral("Durchsuchen ...")),
                                           &dialog);
        connect(btnBrowse, &QPushButton::clicked, this, [&dialog, editDir]{
            const QString dir = QFileDialog::getExistingDirectory(
                &dialog, I18n::t(QStringLiteral("Ordner auswählen")), editDir->text());
            if (!dir.isEmpty())
                editDir->setText(dir);
        });

        auto *editFilter = new QLineEdit(&dialog);
        editFilter->setText(QStringLiteral("*"));
        editFilter->setPlaceholderText(I18n::t(QStringLiteral("z. B. *.md, *.txt")));

        auto *checkCase = new QCheckBox(
            I18n::t(QStringLiteral("Groß-/Kleinschreibung beachten")), &dialog);
        auto *checkSub = new QCheckBox(
            I18n::t(QStringLiteral("Unterverzeichnisse durchsuchen")), &dialog);
        checkSub->setChecked(true);
        auto *checkRegex = new QCheckBox(
            I18n::t(QStringLiteral("Regulärer Ausdruck")), &dialog);

        auto *buttons = new QDialogButtonBox(
            QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
        buttons->button(QDialogButtonBox::Ok)->setText(I18n::t("OK"));
        buttons->button(QDialogButtonBox::Cancel)->setText(I18n::t("Abbrechen"));
        connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

        grid->addWidget(new QLabel(I18n::t(QStringLiteral("Suchen nach:")), &dialog), 0, 0);
        grid->addWidget(editPattern, 0, 1, 1, 2);
        grid->addWidget(new QLabel(I18n::t(QStringLiteral("Ordner:")), &dialog), 1, 0);
        grid->addWidget(editDir, 1, 1);
        grid->addWidget(btnBrowse, 1, 2);
        grid->addWidget(new QLabel(I18n::t(QStringLiteral("Dateifilter:")), &dialog), 2, 0);
        grid->addWidget(editFilter, 2, 1, 1, 2);
        grid->addWidget(checkCase, 3, 0, 1, 3);
        grid->addWidget(checkSub, 4, 0, 1, 3);
        grid->addWidget(checkRegex, 5, 0, 1, 3);
        grid->addWidget(buttons, 6, 0, 1, 3);

        if (dialog.exec() != QDialog::Accepted)
            return;
        runFindInFiles(editPattern->text(), editDir->text(),
                       editFilter->text(), checkCase->isChecked(),
                       checkSub->isChecked(), checkRegex->isChecked());
    }

    void runFindInFiles(const QString &needle, const QString &folder,
                        const QString &filter, bool caseSensitive,
                        bool recursive, bool regex = false)
    {
        if (needle.isEmpty() || folder.isEmpty()
            || !QFileInfo(folder).isDir()) {
            statusBar()->showMessage(
                I18n::t(QStringLiteral("In Dateien suchen: ungültige Eingabe.")), 5000);
            return;
        }
        findTimer->stop();
        findState.reset();
        settings.setValue(QStringLiteral("state/lastdir"), folder);

        const QRegularExpression re = buildSearchPattern(needle, caseSensitive, regex);
        if (!re.isValid()) {
            statusBar()->showMessage(
                I18n::t(QStringLiteral("Ungültiger Suchausdruck: %1")).arg(re.errorString()),
                6000);
            return;
        }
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
        findState = std::make_unique<FindFilesState>();
        findState->regex = re;
        findState->iterator = std::make_unique<QDirIterator>(
            folder, nameFilters, QDir::Files | QDir::Hidden,
            recursive ? QDirIterator::Subdirectories
                      : QDirIterator::NoIteratorFlags);
        if (dockResults->isHidden())
            dockResults->show();
        findCancelButton->show();
        resultsHeader->setText(I18n::t(QStringLiteral("In Dateien suchen: Suche läuft …")));
        processFindInFilesChunk();
    }

    void processFindInFilesChunk()
    {
        if (!findState)
            return;
        FindFilesState &state = *findState;
        QElapsedTimer clock;
        clock.start();
        bool done = false;

        while (clock.elapsed() < FindChunkMs) {
            if (state.matchCount >= MaxFindResults) {
                state.limitReached = true;
                done = true;
                break;
            }
            if (state.currentPath.isEmpty()) {
                if (!state.iterator->hasNext()) {
                    done = true;
                    break;
                }
                const QString path = state.iterator->next();
                const QFileInfo info(path);
                ++state.filesProcessed;
                if (info.size() > 8LL * 1024 * 1024)
                    continue;
                QString error;
                const QString content = readTextFileBest(path, &error);
                if (!error.isEmpty() || content.contains(QLatin1Char('\0')))
                    continue;
                state.currentPath = path;
                state.currentLines = content.split(QLatin1Char('\n'));
                state.currentLine = 0;
                state.currentFileItem = nullptr;
            }

            while (state.currentLine < state.currentLines.size()
                   && state.matchCount < MaxFindResults
                   && clock.elapsed() < FindChunkMs) {
                const int line = state.currentLine;
                QString text = state.currentLines.at(line);
                if (text.endsWith(QLatin1Char('\r')))
                    text.chop(1);
                const int remaining = MaxFindResults - state.matchCount;
                const RegexRunResult regexResult = forEachRegexMatch(
                    state.regex, text, [&](const QRegularExpressionMatch &match) {
                        if (!state.currentFileItem) {
                            const QFileInfo info(state.currentPath);
                            state.currentFileItem = new QTreeWidgetItem(resultsTree);
                            state.currentFileItem->setText(0, info.fileName());
                            state.currentFileItem->setToolTip(0, state.currentPath);
                            state.currentFileItem->setText(1, info.dir().path());
                            state.currentFileItem->setData(0, Qt::UserRole,
                                                           state.currentPath);
                            state.currentFileItem->setData(0, Qt::UserRole + 1, -1);
                            ++state.fileCount;
                        }
                        const int start = match.capturedStart();
                        const int column = codepointDistance(text, 0, start);
                        const int length = codepointDistance(
                            text, start, start + match.capturedLength());
                        auto *hit = new QTreeWidgetItem(state.currentFileItem);
                        hit->setText(0, I18n::t(QStringLiteral("Zeile %1, Spalte %2"))
                                          .arg(line + 1).arg(column + 1));
                        hit->setText(1, searchPreviewText(
                            text, 0, text.size(), start, match.capturedLength()));
                        hit->setData(0, Qt::UserRole, state.currentPath);
                        hit->setData(0, Qt::UserRole + 1, line);
                        hit->setData(0, Qt::UserRole + 2, column);
                        hit->setData(0, Qt::UserRole + 3, length);
                        ++state.matchCount;
                    }, 0, RegexTimeBudgetMs, remaining);
                if (regexResult != RegexRunResult::Completed
                    && state.matchCount < MaxFindResults) {
                    state.regexResult = regexResult;
                    done = true;
                    break;
                }
                ++state.currentLine;
            }

            if (done)
                break;
            if (state.matchCount >= MaxFindResults) {
                state.limitReached = true;
                done = true;
                break;
            }
            if (state.currentLine >= state.currentLines.size()) {
                state.currentPath.clear();
                state.currentLines.clear();
                state.currentFileItem = nullptr;
                state.currentLine = 0;
                continue;
            }
            break;
        }

        if (done) {
            finishFindInFiles(false);
            return;
        }
        resultsHeader->setText(I18n::t(QStringLiteral(
            "Suche läuft: %1 Treffer in %2 Dateien …"))
            .arg(state.matchCount).arg(state.fileCount));
        findTimer->start();
    }

    void finishFindInFiles(bool cancelled)
    {
        findTimer->stop();
        if (!findState)
            return;
        const int matches = findState->matchCount;
        const int files = findState->fileCount;
        const int processed = findState->filesProcessed;
        const bool limited = findState->limitReached;
        const RegexRunResult regexResult = findState->regexResult;
        const QRegularExpression regex = findState->regex;
        findState.reset();
        findCancelButton->hide();
        const QString stateText = cancelled
            ? I18n::t(QStringLiteral("abgebrochen"))
            : limited ? I18n::t(QStringLiteral("Trefferlimit %1 erreicht")).arg(MaxFindResults)
                      : I18n::t(QStringLiteral("abgeschlossen"));
        resultsHeader->setText(I18n::t(QStringLiteral(
            "In Dateien suchen: %1 Treffer in %2 Dateien (%3 geprüft, %4)"))
            .arg(matches).arg(files).arg(processed).arg(stateText));
        statusBar()->showMessage(
            I18n::t(QStringLiteral("%1 Treffer in %2 Dateien (%3)."))
                .arg(matches).arg(files).arg(stateText), 6000);
        reportRegexResult(regexResult, regex);
    }

    void cancelFindInFiles()
    {
        if (findState)
            finishFindInFiles(true);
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
        ed->setSelection(lineFrom, 0, lineTo, codepointLength(last));
    }

    void duplicateLine()
    {
        Editor *ed = currentEditor();
        if (!ed || ed->isReadOnly())
            return;
        int lineFrom = 0, lineTo = 0;
        if (!selectedLineRange(ed, lineFrom, lineTo, false))
            return;
        if (ed->hasSelectedText()) {
            QStringList blockLines;
            for (int line = lineFrom; line <= lineTo; ++line)
                blockLines.append(stripLineEol(ed->text(line)));
            const QString eol = eolString(ed);
            ed->beginUndoAction();
            const QString lastRaw = ed->text(lineTo);
            if (lineTo == ed->lines() - 1
                && !lastRaw.endsWith(QLatin1Char('\n'))
                && !lastRaw.endsWith(QLatin1Char('\r'))) {
                ed->insertAt(eol + blockLines.join(eol),
                             lineTo, codepointLength(lastRaw));
            } else {
                ed->insertAt(blockLines.join(eol) + eol, lineTo + 1, 0);
            }
            ed->endUndoAction();
            return;
        }
        ed->SendScintilla(QsciScintillaBase::SCI_LINEDUPLICATE);
    }

    void deleteLine()
    {
        Editor *ed = currentEditor();
        if (!ed || ed->isReadOnly())
            return;
        int lineFrom = 0, lineTo = 0;
        if (!selectedLineRange(ed, lineFrom, lineTo, false))
            return;
        if (ed->hasSelectedText()) {
            const int lastLineIndex = ed->lines() - 1;
            const int lastLength = codepointLength(stripLineEol(ed->text(lineTo)));
            ed->beginUndoAction();
            if (lineTo < lastLineIndex) {
                ed->setSelection(lineFrom, 0, lineTo + 1, 0);
            } else if (lineFrom > 0) {
                const int previousLength = codepointLength(stripLineEol(ed->text(lineFrom - 1)));
                ed->setSelection(lineFrom - 1, previousLength, lineTo, lastLength);
            } else {
                ed->setSelection(lineFrom, 0, lineTo, lastLength);
            }
            ed->replaceSelectedText(QString());
            ed->endUndoAction();
            return;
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

    static QString stripLineEol(QString text)
    {
        while (!text.isEmpty() && (text.endsWith(QLatin1Char('\n'))
                                  || text.endsWith(QLatin1Char('\r'))))
            text.chop(1);
        return text;
    }

    bool selectedLineRange(Editor *ed, int &lineFrom, int &lineTo,
                           bool wholeDocumentIfNoSelection)
    {
        if (!ed)
            return false;
        int indexFrom = 0, indexTo = 0;
        if (ed->hasSelectedText()) {
            ed->getSelection(&lineFrom, &indexFrom, &lineTo, &indexTo);
            if (indexTo == 0 && lineTo > lineFrom)
                --lineTo;
        } else if (wholeDocumentIfNoSelection) {
            lineFrom = 0;
            lineTo = ed->lines() - 1;
        } else {
            ed->getCursorPosition(&lineFrom, &indexFrom);
            lineTo = lineFrom;
        }
        return lineTo >= lineFrom;
    }

    void transformSelectedLines(
        const std::function<QStringList(const QStringList &)> &transform)
    {
        Editor *ed = currentEditor();
        if (!ed || ed->isReadOnly())
            return;
        int lineFrom = 0, lineTo = 0;
        if (!selectedLineRange(ed, lineFrom, lineTo, true))
            return;

        const long docLen = ed->SendScintilla(QsciScintillaBase::SCI_GETLENGTH);
        const int lastChar = docLen > 0
            ? static_cast<int>(ed->SendScintilla(QsciScintillaBase::SCI_GETCHARAT, docLen - 1))
            : 0;
        const bool hasFinalEol = (lastChar == '\n' || lastChar == '\r');
        const bool finalArtificialLine = hasFinalEol && lineTo > lineFrom
            && lineTo == ed->lines() - 1
            && stripLineEol(ed->text(lineTo)).isEmpty();
        if (finalArtificialLine)
            --lineTo;
        if (lineTo < lineFrom)
            return;

        QStringList linesList;
        for (int line = lineFrom; line <= lineTo; ++line)
            linesList.append(stripLineEol(ed->text(line)));
        linesList = transform(linesList);

        const bool endsAtFollowingLine = finalArtificialLine
                                         || lineTo + 1 < ed->lines();
        const QString eol = eolString(ed);
        ed->beginUndoAction();
        if (linesList.isEmpty() && lineFrom > 0 && !endsAtFollowingLine) {
            const int previousLength = codepointLength(stripLineEol(ed->text(lineFrom - 1)));
            ed->setSelection(lineFrom - 1, previousLength, lineTo,
                             codepointLength(stripLineEol(ed->text(lineTo))));
        } else if (endsAtFollowingLine) {
            ed->setSelection(lineFrom, 0, lineTo + 1, 0);
        } else {
            ed->setSelection(lineFrom, 0, lineTo,
                             codepointLength(stripLineEol(ed->text(lineTo))));
        }
        QString replacement = linesList.join(eol);
        if (endsAtFollowingLine && !linesList.isEmpty())
            replacement += eol;
        ed->replaceSelectedText(replacement);
        if (!linesList.isEmpty()) {
            const int newLineTo = qMin(lineFrom + linesList.size() - 1,
                                       ed->lines() - 1);
            ed->setSelection(lineFrom, 0, newLineTo,
                             codepointLength(stripLineEol(ed->text(newLineTo))));
        } else {
            ed->setCursorPosition(qMin(lineFrom, ed->lines() - 1), 0);
        }
        ed->endUndoAction();
    }

    void sortLinesAsc()
    {
        transformSelectedLines([](QStringList ls) {
            std::stable_sort(ls.begin(), ls.end(),
                             [](const QString &a, const QString &b) {
                                 return a.compare(b, Qt::CaseInsensitive) < 0;
                             });
            return ls;
        });
    }

    void sortLinesDesc()
    {
        transformSelectedLines([](QStringList ls) {
            std::stable_sort(ls.begin(), ls.end(),
                             [](const QString &a, const QString &b) {
                                 return a.compare(b, Qt::CaseInsensitive) > 0;
                             });
            return ls;
        });
    }

    void uniqueLines()
    {
        transformSelectedLines([](const QStringList &ls) {
            QSet<QString> seen;
            QStringList result;
            for (const QString &line : ls) {
                if (!seen.contains(line)) {
                    seen.insert(line);
                    result.append(line);
                }
            }
            return result;
        });
    }

    void removeEmptyLines()
    {
        transformSelectedLines([](QStringList ls) {
            ls.erase(std::remove_if(ls.begin(), ls.end(),
                                    [](const QString &line) { return line.isEmpty(); }),
                     ls.end());
            return ls;
        });
    }

    void removeBlankLines()
    {
        transformSelectedLines([](QStringList ls) {
            ls.erase(std::remove_if(ls.begin(), ls.end(),
                                    [](const QString &line) {
                                        return line.trimmed().isEmpty();
                                    }),
                     ls.end());
            return ls;
        });
    }

    void numberLines()
    {
        int nextNumber = 1;
        transformSelectedLines([&nextNumber](QStringList ls) {
            const int width = QString::number(ls.size()).size();
            for (QString &line : ls) {
                line = QStringLiteral("%1. %2")
                           .arg(nextNumber++, width)
                           .arg(line);
            }
            return ls;
        });
    }

    void joinLines()
    {
        transformSelectedLines([](const QStringList &ls) {
            return ls.isEmpty() ? QStringList() : QStringList{ls.join(QLatin1Char(' '))};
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
            } else if (ch.isSpace() || ch.isPunct()) {
                atWordStart = true;
            }
        }
        return r;
    }

    static QString sentenceCaseText(const QString &s)
    {
        QString result(s);
        bool atSentenceStart = true;
        for (QChar &ch : result) {
            if (ch.isLetter()) {
                ch = atSentenceStart ? ch.toUpper() : ch.toLower();
                atSentenceStart = false;
            } else if (ch == QLatin1Char('.') || ch == QLatin1Char('!')
                       || ch == QLatin1Char('?') || ch == QLatin1Char('\n')
                       || ch == QLatin1Char('\r')) {
                atSentenceStart = true;
            }
        }
        return result;
    }

    static QString invertCaseText(const QString &s)
    {
        QString result(s);
        for (QChar &ch : result) {
            if (ch.isLower())
                ch = ch.toUpper();
            else if (ch.isUpper())
                ch = ch.toLower();
        }
        return result;
    }

    static QString convertCaseText(const QString &text, int mode)
    {
        switch (mode) {
        case 0: return text.toUpper();
        case 1: return text.toLower();
        case 2: return titleCaseText(text);
        case 3: return sentenceCaseText(text);
        case 4: return invertCaseText(text);
        default: return text;
        }
    }

    void convertCase(int mode)
    {
        Editor *ed = currentEditor();
        if (!ed || ed->isReadOnly())
            return;
        if (ed->hasSelectedText()) {
            ed->beginUndoAction();
            ed->replaceSelectedText(convertCaseText(ed->selectedText(), mode));
            ed->endUndoAction();
            return;
        }
        int line = 0, index = 0;
        ed->getCursorPosition(&line, &index);
        const QString lineText = ed->text(line);
        const int cursor = utf16PositionForCodepoint(lineText, index);
        int from = cursor, to = cursor;
        while (from > 0) {
            const int previous = previousUtf16Position(lineText, from);
            if (!isWordCharacterAt(lineText, previous))
                break;
            from = previous;
        }
        while (to < lineText.size() && isWordCharacterAt(lineText, to))
            to = nextUtf16Position(lineText, to);
        if (from == to)
            return;
        const int selectionFrom = codepointDistance(lineText, 0, from);
        const int selectionTo = codepointDistance(lineText, 0, to);
        ed->beginUndoAction();
        ed->setSelection(line, selectionFrom, line, selectionTo);
        ed->replaceSelectedText(convertCaseText(lineText.mid(from, to - from), mode));
        ed->endUndoAction();
    }

    void upperCase() { convertCase(0); }
    void lowerCase() { convertCase(1); }
    void titleCase() { convertCase(2); }
    void sentenceCase() { convertCase(3); }
    void invertCase() { convertCase(4); }

    // ---------------------------------------------------- Line comment

    static QString commentTokenFor(const QString &lang)
    {
        return npplx::commentToken(lang);
    }

    static QString commentEndTokenFor(const QString &lang, const QString &token)
    {
        if (token == QLatin1String("<!--")) return QStringLiteral("-->");
        if (token == QLatin1String("/*")) return QStringLiteral("*/");
        if (token == QLatin1String("(*")) return QStringLiteral("*)");
        if (token == QLatin1String("{{--")) return QStringLiteral("--}}");
        if (token == QLatin1String("{#")) return QStringLiteral("#}");
        if (token == QLatin1String("\"") && lang == QLatin1String("Smalltalk"))
            return token;
        return QString();
    }

    void toggleLineComment()
    {
        Editor *ed = currentEditor();
        if (!ed || ed->isReadOnly())
            return;
        const QString token = commentTokenFor(ed->lang);
        if (token.isEmpty()) {
            statusBar()->showMessage(
                I18n::t(QStringLiteral("Für diese Sprache ist kein Kommentar definiert.")),
                4000);
            return;
        }
        const QString endToken = commentEndTokenFor(ed->lang, token);
        int lineFrom = 0, lineTo = 0;
        if (!selectedLineRange(ed, lineFrom, lineTo, false))
            return;

        const bool wordToken = !token.isEmpty() && token.back().isLetterOrNumber();
        bool allCommented = true;
        for (int line = lineFrom; line <= lineTo; ++line) {
            const QString text = stripLineEol(ed->text(line)).trimmed();
            if (text.isEmpty())
                continue;
            bool commented = false;
            if (endToken.isEmpty()) {
                if (text.startsWith(token)) {
                    commented = !wordToken
                        || text.size() == token.size()
                        || text.at(token.size()).isSpace();
                }
            } else {
                commented = text.size() >= token.size() + endToken.size()
                    && text.startsWith(token) && text.endsWith(endToken);
            }
            if (!commented) {
                allCommented = false;
                break;
            }
        }

        QStringList result;
        for (int line = lineFrom; line <= lineTo; ++line) {
            QString text = stripLineEol(ed->text(line));
            int lead = 0;
            while (lead < text.size() && text.at(lead).isSpace())
                ++lead;
            if (lead == text.size()) {
                result.append(text);
                continue;
            }
            if (allCommented && endToken.isEmpty()) {
                const int index = text.indexOf(token);
                if (index >= 0) {
                    text.remove(index, token.size());
                    if (index < text.size() && text.at(index) == QLatin1Char(' '))
                        text.remove(index, 1);
                }
            } else if (allCommented) {
                const int end = text.lastIndexOf(endToken);
                if (end >= lead + token.size()) {
                    text.remove(end, endToken.size());
                    if (end > lead && text.at(end - 1) == QLatin1Char(' '))
                        text.remove(end - 1, 1);
                    text.remove(lead, token.size());
                    if (lead < text.size() && text.at(lead) == QLatin1Char(' '))
                        text.remove(lead, 1);
                }
            } else if (endToken.isEmpty()) {
                text.insert(lead, token + QLatin1Char(' '));
            } else {
                text.insert(lead, token + QLatin1Char(' '));
                text.append(QLatin1Char(' ') + endToken);
            }
            result.append(text);
        }

        const int lastLength = codepointLength(stripLineEol(ed->text(lineTo)));
        ed->beginUndoAction();
        ed->setSelection(lineFrom, 0, lineTo, lastLength);
        ed->replaceSelectedText(result.join(eolString(ed)));
        ed->setSelection(lineFrom, 0, lineTo, codepointLength(result.last()));
        ed->endUndoAction();
    }

    static QPair<QString, QString> blockCommentTokensFor(const QString &lang)
    {
        const QString token = commentTokenFor(lang);
        if (token == QLatin1String("<!--"))
            return {token, QStringLiteral("-->")};
        if (token == QLatin1String("(*"))
            return {token, QStringLiteral("*)")};
        if (token == QLatin1String("{{--"))
            return {token, QStringLiteral("--}}")};
        if (token == QLatin1String("{#"))
            return {token, QStringLiteral("#}")};
        if (lang == QLatin1String("Python"))
            return {QStringLiteral("\"\"\""), QStringLiteral("\"\"\"")};
        if (lang == QLatin1String("Lua"))
            return {QStringLiteral("--[["), QStringLiteral("]]")};
        if (lang == QLatin1String("Haskell"))
            return {QStringLiteral("{-"), QStringLiteral("-}")};
        if (token == QLatin1String("\"") && lang == QLatin1String("Smalltalk"))
            return {token, token};
        if (token == QLatin1String("//") || token == QLatin1String("/*")
            || lang.contains(QLatin1String("SQL")))
            return {QStringLiteral("/*"), QStringLiteral("*/")};
        return {QString(), QString()};
    }

    void toggleBlockComment()
    {
        Editor *ed = currentEditor();
        if (!ed || ed->isReadOnly())
            return;
        const auto tokens = blockCommentTokensFor(ed->lang);
        const QString &startToken = tokens.first;
        const QString &endToken = tokens.second;
        if (startToken.isEmpty() || endToken.isEmpty()) {
            statusBar()->showMessage(I18n::t(
                "Für diese Sprache ist kein Blockkommentar definiert."), 5000);
            return;
        }

        ed->beginUndoAction();
        if (ed->hasSelectedText()) {
            const long selectionStart = ed->SendScintilla(
                QsciScintillaBase::SCI_GETSELECTIONSTART);
            QString text = ed->selectedText();
            const QString trimmed = text.trimmed();
            const bool commented = trimmed.size() >= startToken.size() + endToken.size()
                && trimmed.startsWith(startToken) && trimmed.endsWith(endToken);
            if (commented) {
                const int start = text.indexOf(startToken);
                const int end = text.lastIndexOf(endToken);
                text.remove(end, endToken.size());
                if (end > start && text.at(end - 1) == QLatin1Char(' '))
                    text.remove(end - 1, 1);
                text.remove(start, startToken.size());
                if (start < text.size() && text.at(start) == QLatin1Char(' '))
                    text.remove(start, 1);
            } else {
                text = startToken + QLatin1Char(' ') + text
                       + QLatin1Char(' ') + endToken;
            }
            ed->replaceSelectedText(text);
            const long selectionEnd = selectionStart + text.toUtf8().size();
            ed->SendScintilla(QsciScintillaBase::SCI_SETSELECTIONSTART, selectionStart);
            ed->SendScintilla(QsciScintillaBase::SCI_SETSELECTIONEND, selectionEnd);
            ed->SendScintilla(QsciScintillaBase::SCI_SETCURRENTPOS, selectionEnd);
        } else {
            int line = 0, index = 0;
            ed->getCursorPosition(&line, &index);
            QString text = stripLineEol(ed->text(line));
            const QString trimmed = text.trimmed();
            const bool commented = trimmed.size() >= startToken.size() + endToken.size()
                && trimmed.startsWith(startToken) && trimmed.endsWith(endToken);
            int lead = 0;
            while (lead < text.size() && text.at(lead).isSpace())
                ++lead;
            if (commented) {
                const int end = text.lastIndexOf(endToken);
                text.remove(end, endToken.size());
                if (end > lead && text.at(end - 1) == QLatin1Char(' '))
                    text.remove(end - 1, 1);
                text.remove(lead, startToken.size());
                if (lead < text.size() && text.at(lead) == QLatin1Char(' '))
                    text.remove(lead, 1);
            } else if (lead < text.size()) {
                text.insert(lead, startToken + QLatin1Char(' '));
                text.append(QLatin1Char(' ') + endToken);
            } else {
                ed->endUndoAction();
                return;
            }
            ed->setSelection(line, 0, line, codepointLength(stripLineEol(ed->text(line))));
            ed->replaceSelectedText(text);
        }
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

    void bookmarkLinesOp(const QString &op)
    {
        Editor *ed = currentEditor();
        if (!ed || ed->bmMarker < 0)
            return;
        const unsigned int mask = 1u << ed->bmMarker;
        const int n = ed->lines();
        if (op == QLatin1String("invert")) {
            for (int i = 0; i < n; ++i)
                toggleBookmarkAt(ed, i);
            return;
        }
        QStringList picked, kept;
        for (int i = 0; i < n; ++i) {
            const bool hasBm = (ed->markersAtLine(i) & mask) != 0;
            QString ln = ed->text(i);
            while (ln.endsWith(QLatin1Char('\n')) || ln.endsWith(QLatin1Char('\r')))
                ln.chop(1);
            if (hasBm)
                picked << ln;
            else
                kept << ln;
        }
        if (op == QLatin1String("copy") || op == QLatin1String("cut")) {
            if (!picked.isEmpty())
                QApplication::clipboard()->setText(picked.join(QLatin1Char('\n')));
            if (op == QLatin1String("copy")) {
                statusBar()->showMessage(
                    I18n::t(QStringLiteral("%1 markierte Zeilen kopiert.")).arg(picked.size()), 3000);
                return;
            }
        }
        if (ed->isReadOnly())
            return;
        const QStringList &out = (op == QLatin1String("del_unmarked")) ? picked : kept;
        const QString eol = (ed->eolMode() == QsciScintilla::EolWindows) ? QStringLiteral("\r\n")
                          : (ed->eolMode() == QsciScintilla::EolMac) ? QStringLiteral("\r")
                                                                     : QStringLiteral("\n");
        const QByteArray utf8 = out.join(eol).toUtf8();
        ed->beginUndoAction();
        ed->SendScintilla(QsciScintillaBase::SCI_CLEARALL);
        if (!utf8.isEmpty())
            ed->SendScintilla(QsciScintillaBase::SCI_ADDTEXT,
                              static_cast<uintptr_t>(utf8.size()), utf8.constData());
        ed->endUndoAction();
    }

    void applyStyleToken(int styleIdx)
    {
        Editor *ed = currentEditor();
        if (!ed || styleIdx < 0 || styleIdx >= 5)
            return;
        QString word = ed->selectedText();
        if (word.isEmpty()) {
            const long pos = ed->SendScintilla(QsciScintillaBase::SCI_GETCURRENTPOS);
            const long ws = ed->SendScintilla(QsciScintillaBase::SCI_WORDSTARTPOSITION,
                                              static_cast<uintptr_t>(pos), 1);
            const long we = ed->SendScintilla(QsciScintillaBase::SCI_WORDENDPOSITION,
                                              static_cast<uintptr_t>(pos), 1);
            if (we > ws) {
                const int len = static_cast<int>(we - ws);
                QByteArray buf(len + 1, '\0');
                ed->SendScintilla(QsciScintillaBase::SCI_GETTEXTRANGE,
                                  static_cast<uintptr_t>(ws),
                                  static_cast<void *>(buf.data()));
                word = QString::fromUtf8(buf.constData(), len);
            }
        }
        const QByteArray needle = word.toUtf8();
        if (needle.isEmpty())
            return;
        static const char *const kCols[5] = {
            "#F59E0B", "#10B981", "#3B82F6", "#EC4899", "#8B5CF6"
        };
        const int ind = 9 + styleIdx;
        ed->SendScintilla(QsciScintillaBase::SCI_INDICSETSTYLE, ind, QsciScintillaBase::INDIC_ROUNDBOX);
        ed->SendScintilla(QsciScintillaBase::SCI_INDICSETFORE, ind, QColor(QLatin1String(kCols[styleIdx])));
        ed->SendScintilla(QsciScintillaBase::SCI_INDICSETALPHA, ind, 70);
        const long docLen = ed->SendScintilla(QsciScintillaBase::SCI_GETLENGTH);
        ed->SendScintilla(QsciScintillaBase::SCI_SETINDICATORCURRENT, ind);
        ed->SendScintilla(QsciScintillaBase::SCI_INDICATORCLEARRANGE, 0, docLen);
        const long savedFlags = ed->SendScintilla(QsciScintillaBase::SCI_GETSEARCHFLAGS);
        const long savedStart = ed->SendScintilla(QsciScintillaBase::SCI_GETTARGETSTART);
        const long savedEnd = ed->SendScintilla(QsciScintillaBase::SCI_GETTARGETEND);
        ed->SendScintilla(QsciScintillaBase::SCI_SETSEARCHFLAGS, 0);
        long pos = 0;
        int hits = 0;
        while (pos < docLen && hits < 2000) {
            ed->SendScintilla(QsciScintillaBase::SCI_SETTARGETSTART, pos);
            ed->SendScintilla(QsciScintillaBase::SCI_SETTARGETEND, docLen);
            const long f = ed->SendScintilla(QsciScintillaBase::SCI_SEARCHINTARGET,
                                             static_cast<uintptr_t>(needle.size()), needle.constData());
            if (f < 0)
                break;
            const long fe = ed->SendScintilla(QsciScintillaBase::SCI_GETTARGETEND);
            ed->SendScintilla(QsciScintillaBase::SCI_INDICATORFILLRANGE, f, fe - f);
            pos = qMax(fe, f + 1);
            ++hits;
        }
        ed->SendScintilla(QsciScintillaBase::SCI_SETSEARCHFLAGS, savedFlags);
        ed->SendScintilla(QsciScintillaBase::SCI_SETTARGETSTART, savedStart);
        ed->SendScintilla(QsciScintillaBase::SCI_SETTARGETEND, savedEnd);
        statusBar()->showMessage(
            I18n::t(QStringLiteral("Stil %1: %2 Treffer hervorgehoben.")).arg(styleIdx + 1).arg(hits), 3000);
    }

    void clearStyleTokens()
    {
        Editor *ed = currentEditor();
        if (!ed)
            return;
        const long docLen = ed->SendScintilla(QsciScintillaBase::SCI_GETLENGTH);
        for (int i = 0; i < 5; ++i) {
            ed->SendScintilla(QsciScintillaBase::SCI_SETINDICATORCURRENT, 9 + i);
            ed->SendScintilla(QsciScintillaBase::SCI_INDICATORCLEARRANGE, 0, docLen);
        }
    }

    void toggleSplitView(bool on)
    {
        if (!editorSplitter)
            return;
        if (!on) {
            if (splitEditor) {
                if (splitDocPtr) {
                    splitEditor->SendScintilla(QsciScintillaBase::SCI_RELEASEDOCUMENT, 0, splitDocPtr);
                    splitDocPtr = nullptr;
                }
                splitEditor->hide();
                splitEditor->deleteLater();
                splitEditor.clear();
            }
            return;
        }
        Editor *src = currentEditor();
        if (!src)
            return;
        if (!splitEditor) {
            splitEditor = new Editor(editorSplitter);
            splitEditor->setFont(font);
            applyColors(splitEditor);
            editorSplitter->addWidget(splitEditor);
            editorSplitter->setSizes({editorSplitter->width() / 2, editorSplitter->width() / 2});
        }
        void *docPtr = reinterpret_cast<void *>(
            src->SendScintilla(QsciScintillaBase::SCI_GETDOCPOINTER));
        if (docPtr && docPtr != splitDocPtr) {
            if (splitDocPtr)
                splitEditor->SendScintilla(QsciScintillaBase::SCI_RELEASEDOCUMENT, 0, splitDocPtr);
            src->SendScintilla(QsciScintillaBase::SCI_ADDREFDOCUMENT, 0, docPtr);
            splitEditor->SendScintilla(QsciScintillaBase::SCI_SETDOCPOINTER, 0, docPtr);
            splitDocPtr = docPtr;
        }
        splitEditor->show();
    }

    void showTabContextMenu(int idx, const QPoint &globalPos)
    {
        if (idx < 0 || idx >= tabs->count())
            return;
        tabs->setCurrentIndex(idx);
        Editor *ed = static_cast<Editor *>(tabs->widget(idx));
        QMenu menu(this);
        connect(menu.addAction(I18n::t(QStringLiteral("Tab schließen"))), &QAction::triggered,
                this, [this, idx]{ closeTab(idx); });
        connect(menu.addAction(I18n::t(QStringLiteral("Andere Tabs schließen"))), &QAction::triggered,
                this, [this, ed]{
                    for (int i = tabs->count() - 1; i >= 0; --i)
                        if (tabs->widget(i) != ed && !closeTab(i))
                            break;
                });
        connect(menu.addAction(I18n::t(QStringLiteral("Alle Tabs schließen"))), &QAction::triggered,
                this, [this]{ closeAll(); });
        menu.addSeparator();
        if (ed && !ed->filepath.isEmpty()) {
            connect(menu.addAction(I18n::t(QStringLiteral("Neu laden"))), &QAction::triggered,
                    this, [this]{ reloadCurrentFile(); });
            connect(menu.addAction(I18n::t(QStringLiteral("Dateipfad kopieren"))), &QAction::triggered,
                    this, [this, ed]{
                        QApplication::clipboard()->setText(ed->filepath);
                        statusBar()->showMessage(I18n::t(QStringLiteral("Pfad kopiert.")), 3000);
                    });
            connect(menu.addAction(I18n::t(QStringLiteral("Enthaltenden Ordner öffnen"))), &QAction::triggered,
                    this, [ed]{ QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(ed->filepath).absolutePath())); });
        }
        menu.addSeparator();
        connect(menu.addAction(I18n::t(QStringLiteral("Geteilte Ansicht umschalten"))), &QAction::triggered,
                this, [this]{
                    if (actSplitView)
                        actSplitView->toggle();
                });
        menu.exec(globalPos);
    }

    void onExternalFileChanged(const QString &path)
    {
        if (fsWatcher && QFileInfo::exists(path) && !fsWatcher->files().contains(path))
            fsWatcher->addPath(path);
        Editor *ed = currentEditor();
        if (!ed || ed->filepath.isEmpty() || !pathsReferToSameFile(ed->filepath, path))
            return;
        if (!QFileInfo::exists(path)) {
            statusBar()->showMessage(
                I18n::t(QStringLiteral("Datei wurde extern gelöscht: %1")).arg(path), 6000);
            return;
        }
        statusBar()->showMessage(
            I18n::t(QStringLiteral("Datei extern geändert — Ctrl+Alt+R zum Neu laden.")), 6000);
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

        QString details = I18n::t("Zeilen: %1\nWörter: %2\nZeichen: %3")
            .arg(ed->lines()).arg(words).arg(text.size());
        if (ed->hasSelectedText()) {
            const QString sel = ed->selectedText();
            int selWords = 0;
            auto st = wordRe.globalMatch(sel);
            while (st.hasNext()) { st.next(); ++selWords; }
            details += QLatin1Char('\n') + I18n::t("Auswahl: %1 Zeichen, %2 Wörter")
                .arg(sel.size()).arg(selWords);
        }

        QMessageBox::information(
            this, I18n::t(QStringLiteral("Dokumentstatistik")), details);
    }

    QList<QAction *> commandActions() const
    {
        QList<QAction *> result;
        std::function<void(QMenu *)> collect = [&](QMenu *menu) {
            for (QAction *action : menu->actions()) {
                if (action->menu()) {
                    collect(action->menu());
                } else if (!action->isSeparator() && action->isVisible()
                           && action->isEnabled()) {
                    result.append(action);
                }
            }
        };
        for (QAction *action : menuBar()->actions())
            if (action->menu())
                collect(action->menu());
        return result;
    }

    void showCommandPalette()
    {
        QDialog dialog(this);
        dialog.setWindowTitle(I18n::t(QStringLiteral("Befehlspalette")));
        dialog.setMinimumSize(640, 440);
        auto *layout = new QVBoxLayout(&dialog);
        layout->setContentsMargins(16, 16, 16, 16);
        layout->setSpacing(8);
        auto *filter = new QLineEdit(&dialog);
        filter->setPlaceholderText(I18n::t(QStringLiteral("Befehl suchen …")));
        filter->setMinimumHeight(44);
        layout->addWidget(filter);
        auto *list = new QListWidget(&dialog);
        list->setUniformItemSizes(true);
        filter->installEventFilter(new KeyForwardEventFilter(list, &dialog));
        layout->addWidget(list, 1);
        auto *hint = new QLabel(
            I18n::t(QStringLiteral("Pfeiltasten: auswählen | Enter: ausführen | Esc: abbrechen")),
            &dialog);
        layout->addWidget(hint);

        for (QAction *action : commandActions()) {
            QString text = action->text();
            text.remove(QLatin1Char('&'));
            const QString shortcut = action->shortcut().toString(QKeySequence::NativeText);
            if (!shortcut.isEmpty())
                text += QStringLiteral("    [%1]").arg(shortcut);
            auto *item = new QListWidgetItem(text, list);
            item->setData(Qt::UserRole, static_cast<qulonglong>(
                reinterpret_cast<quintptr>(action)));
            item->setSizeHint(QSize(200, 44));
        }
        auto selectFirstVisible = [list] {
            int row = -1;
            for (int i = 0; i < list->count(); ++i) {
                if (!list->item(i)->isHidden()) {
                    row = i;
                    break;
                }
            }
            list->setCurrentRow(row);
        };
        connect(filter, &QLineEdit::textChanged, this,
                [list, selectFirstVisible](const QString &text) {
            for (int i = 0; i < list->count(); ++i) {
                QListWidgetItem *item = list->item(i);
                item->setHidden(!item->text().contains(text, Qt::CaseInsensitive));
            }
            selectFirstVisible();
        });
        connect(filter, &QLineEdit::returnPressed, &dialog, &QDialog::accept);
        connect(list, &QListWidget::itemActivated, &dialog,
                [&dialog](QListWidgetItem *) { dialog.accept(); });
        if (list->count() > 0)
            list->setCurrentRow(0);
        filter->setFocus();
        if (dialog.exec() != QDialog::Accepted)
            return;
        QListWidgetItem *item = list->currentItem();
        if (!item || item->isHidden())
            return;
        QAction *action = reinterpret_cast<QAction *>(
            static_cast<quintptr>(item->data(Qt::UserRole).toULongLong()));
        if (action)
            action->trigger();
    }

    void showLanguageDialog()
    {
        QDialog dialog(this);
        dialog.setWindowTitle(I18n::t(QStringLiteral("Sprache")));
        dialog.setMinimumSize(640, 440);
        auto *layout = new QVBoxLayout(&dialog);
        layout->setContentsMargins(16, 16, 16, 16);
        layout->setSpacing(8);
        auto *filter = new QLineEdit(&dialog);
        filter->setPlaceholderText(I18n::t(QStringLiteral("Sprache suchen …")));
        filter->setMinimumHeight(44);
        layout->addWidget(filter);
        auto *list = new QListWidget(&dialog);
        list->setUniformItemSizes(true);
        filter->installEventFilter(new KeyForwardEventFilter(list, &dialog));
        layout->addWidget(list, 1);
        layout->addWidget(new QLabel(I18n::t(
            QStringLiteral("Pfeiltasten: auswählen | Enter: ausführen | Esc: abbrechen")),
            &dialog));

        int currentRow = -1;
        for (const I18n::Pack &pack : I18n::instance().packs()) {
            QString label = pack.nativeName;
            if (pack.englishName != pack.nativeName)
                label += QStringLiteral(" · ") + pack.englishName;
            label += QStringLiteral(" · %1% · %2")
                         .arg(pack.coverage).arg(pack.locale);
            auto *item = new QListWidgetItem(label, list);
            item->setData(Qt::UserRole, pack.locale);
            item->setSizeHint(QSize(200, 44));
            if (pack.locale == I18n::instance().locale()) {
                item->setIcon(style()->standardIcon(QStyle::SP_DialogApplyButton));
                currentRow = list->count() - 1;
            }
        }
        if (list->count() == 0) {
            auto *empty = new QListWidgetItem(I18n::t(QStringLiteral("(leer)")), list);
            empty->setFlags(Qt::NoItemFlags);
        }
        auto selectFirstVisible = [list] {
            int row = -1;
            for (int i = 0; i < list->count(); ++i) {
                if (!list->item(i)->isHidden()) {
                    row = i;
                    break;
                }
            }
            list->setCurrentRow(row);
        };
        connect(filter, &QLineEdit::textChanged, this,
                [list, selectFirstVisible](const QString &text) {
            for (int i = 0; i < list->count(); ++i) {
                QListWidgetItem *item = list->item(i);
                item->setHidden(!item->text().contains(text, Qt::CaseInsensitive));
            }
            selectFirstVisible();
        });
        connect(filter, &QLineEdit::returnPressed, &dialog, &QDialog::accept);
        connect(list, &QListWidget::itemActivated, &dialog,
                [&dialog](QListWidgetItem *) { dialog.accept(); });
        if (currentRow >= 0) {
            list->setCurrentRow(currentRow);
            list->scrollToItem(list->item(currentRow), QAbstractItemView::PositionAtCenter);
        } else if (list->count() > 0) {
            list->setCurrentRow(0);
        }
        filter->setFocus();
        if (dialog.exec() != QDialog::Accepted)
            return;
        QListWidgetItem *item = list->currentItem();
        if (!item || item->isHidden())
            return;
        const QString locale = item->data(Qt::UserRole).toString();
        if (locale.isEmpty())
            return;
        settings.setValue(QStringLiteral("ui/locale"), locale);
        statusBar()->showMessage(I18n::t(
            "Sprache gespeichert. Bitte NppLX neu starten."), 8000);
    }

    void showManual()
    {
        QDialog dialog(this);
        dialog.setWindowTitle(I18n::t("Bedienungsanleitung"));
        dialog.resize(1100, 720);
        auto *layout = new QVBoxLayout(&dialog);
        layout->setContentsMargins(16, 16, 16, 16);
        layout->setSpacing(8);
        auto *filter = new QLineEdit(&dialog);
        filter->setPlaceholderText(I18n::t("Handbuch durchsuchen …"));
        filter->setMinimumHeight(44);
        layout->addWidget(filter);
        auto *tree = new QTreeWidget(&dialog);
        filter->installEventFilter(new KeyForwardEventFilter(tree, &dialog));
        tree->setColumnCount(4);
        tree->setHeaderLabels({I18n::t("Kategorie"), I18n::t("Funktion"),
                               I18n::t("Tastenkombination"), I18n::t("Erklärung")});
        tree->setWordWrap(true);
        tree->setTextElideMode(Qt::ElideNone);
        tree->setAlternatingRowColors(true);
        tree->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
        tree->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
        tree->header()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
        tree->header()->setSectionResizeMode(3, QHeaderView::Stretch);
        layout->addWidget(tree, 1);
        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
        buttons->button(QDialogButtonBox::Close)->setText(I18n::t("Schließen"));
        buttons->setMinimumHeight(44);
        connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        layout->addWidget(buttons);

        QHash<QString, QTreeWidgetItem *> categories;
        auto categoryItem = [&](const QString &name) {
            if (QTreeWidgetItem *existing = categories.value(name, nullptr))
                return existing;
            auto *item = new QTreeWidgetItem(tree);
            item->setText(0, name);
            item->setFirstColumnSpanned(true);
            categories.insert(name, item);
            return item;
        };
        auto addEntry = [&](const QString &category, const QString &function,
                            const QString &shortcut, const QString &description) {
            auto *item = new QTreeWidgetItem(categoryItem(category));
            item->setText(0, category);
            item->setText(1, function);
            item->setText(2, shortcut);
            item->setText(3, description);
            for (int column = 0; column < 4; ++column)
                item->setToolTip(column, description);
        };
        struct ManualEntry {
            const char *category;
            const char *function;
            const char *shortcut;
            const char *description;
        };
        static const QVector<ManualEntry> entries = {
            {"Erste Schritte", "Bedienungsanleitung", "F1",
             "Öffnet dieses Handbuch. Esc schließt es; die Filterzeile durchsucht alle Einträge."},
            {"Erste Schritte", "Befehlspalette", "Ctrl+K",
             "Durchsucht Menübefehle. Pfeiltasten wählen, Enter führt aus, Esc bricht ab."},
            {"Erste Schritte", "Handbuch filtern / navigieren", "Ctrl+F / Pfeiltasten / Esc",
             "Ctrl+F springt in die Filterzeile. Pfeiltasten steuern den Baum, Esc schließt das Handbuch."},
            {"Editor", "Wortweise Navigation / Löschen", "Ctrl+Left / Ctrl+Right / Ctrl+Backspace / Ctrl+Delete",
             "Bewegt den Cursor wortweise oder löscht das vorherige bzw. nächste Wort."},
            {"Editor", "Zeilen- und Dokumentgrenzen", "Home / End / Ctrl+Home / Ctrl+End",
             "Springt zum Zeilenanfang oder -ende beziehungsweise zum Dokumentanfang oder -ende."},
            {"Editor", "Auswahl und Einzug", "Shift+Pfeile / Tab / Shift+Tab",
             "Shift erweitert die Auswahl. Tab und Shift+Tab rücken aktuelle oder ausgewählte Zeilen ein oder aus."},
            {"Erste Schritte", "Neue Datei / Öffnen / Speichern", "Ctrl+N / Ctrl+O / Ctrl+S",
             "Speichern ist atomar: Bei einem Schreibfehler bleiben Originaldatei und Modified-Markierung erhalten."},
            {"Tabs", "Nächster / vorheriger Tab", "Ctrl+Tab / Ctrl+Shift+Tab oder Ctrl+PageDown / Ctrl+PageUp",
             "Wechselt zwischen geöffneten Dokumenten. Ctrl+W schließt den aktiven Tab."},
            {"Suchen", "Suchen / Ersetzen", "Ctrl+F / Ctrl+H",
             "Unterstützt Case, Whole Word, PCRE2-Regex mit Zeit-/Match-Limits, Auswahlbereich und leere Treffer inklusive Dateiende."},
            {"Suchen", "Nächster / vorheriger Treffer", "F3 / Shift+F3",
             "Springt vorwärts oder rückwärts, ohne die Unicode-Positionen zu vertauschen."},
            {"Suchen", "In Dateien suchen", "Ctrl+Shift+F",
             "Durchsucht rekursiv inklusive versteckter Dateien und optional mit Regex. Die UI bleibt reaktionsfähig; Abbrechen ist möglich."},
            {"Zeilen", "Duplizieren / Löschen / Verbinden", "Ctrl+D / Ctrl+L / Ctrl+J",
             "Behandelt ganze Zeilen. Eine Auswahl bis Spalte 1 der Folgezeile schließt diese Folgezeile nicht ein."},
            {"Zeilen", "Zeilenkommentar / Blockkommentar", "Ctrl+Q / Ctrl+/ (Linie); Ctrl+Shift+Q / Ctrl+Shift+/ (Block)",
             "Schaltet sprachenabhängige Linien- oder paarweise Blockkommentare um."},
            {"Zeilen", "Zeile verschieben", "Ctrl+Shift+Up / Ctrl+Shift+Down",
             "Verschiebt die aktuellen oder ausgewählten Zeilen nach oben bzw. unten."},
            {"Text", "Gross- / Kleinschreibung", "Ctrl+Shift+U / Ctrl+U",
             "Wandelt Auswahl oder aktuelles Wort um. Titel-, Satz- und Umkehrfunktionen stehen im Menü."},
            {"Lesezeichen", "Umschalten / weiter / zurück", "Ctrl+F2 / F2 / Shift+F2",
             "Setzt Lesezeichen in der Margin und springt zyklisch zwischen ihnen."},
            {"Ansicht", "Zoom", "Ctrl++ / Ctrl+- / Ctrl+0",
             "Vergrößert, verkleinert oder setzt die Schriftgröße zurück."},
            {"Ansicht", "Markdown / Vollbild / Vordergrund", "F9 / F11 / F12",
             "Schaltet Markdown-Vorschau, Vollbild und Immer-im-Vordergrund um."},
            {"Code", "Start / Stopp", "F5 / Shift+F5",
             "Run ist Opt-in und nutzt eine frische temporäre Pufferkopie. Stopp beendet Prozessgruppe bzw. Container."},
            {"Code", "Zeitlimit und Docker", "60 Sekunden",
             "Nach 60 Sekunden wird gestoppt. Fehlendes Docker löst niemals still eine lokale Ausführung aus."},
            {"Dateien", "Codierungen", "UTF-8 / UTF-16 / ANSI",
             "BOMs bleiben beim Speichern erhalten. ANSI mit nicht darstellbaren Zeichen wird abgelehnt. Eingabelimit: 64 MiB."},
            {"Sprachpakete", "Installation", "JSON in den Sprachpaket-Ordner",
             "JSON-Pack in den geöffneten Ordner kopieren und NppLX neu starten. Fehlende Texte nutzen Englisch, danach Deutsch."},
            {"CLI", "PDF erzeugen", "npplx --to-pdf input.md output.pdf",
             "--plain erzwingt Klartext. Exit 0: OK, 1: Lese-/Schreibfehler, 2: Usage-Fehler."},
        };
        for (const ManualEntry &entry : entries)
            addEntry(I18n::t(entry.category), I18n::t(entry.function),
                     QString::fromUtf8(entry.shortcut), I18n::t(entry.description));

        std::function<void(QMenu *, const QString &)> collect =
            [&](QMenu *menu, const QString &parentPath) {
            for (QAction *action : menu->actions()) {
                QString text = action->text();
                text.remove(QLatin1Char('&'));
                if (action->menu()) {
                    const QString path = parentPath.isEmpty() ? text
                        : parentPath + QStringLiteral(" / ") + text;
                    collect(action->menu(), path);
                } else if (!action->isSeparator()) {
                    const QString shortcut = action->shortcut().toString(
                        QKeySequence::NativeText);
                    QString description = action->toolTip();
                    if (description.isEmpty() || description == text)
                        description = I18n::t(
                            "Menübefehl in %1. Die Kurzanleitung oben erklärt die wichtigsten Arbeitsabläufe.")
                            .arg(parentPath);
                    addEntry(parentPath, text, shortcut, description);
                }
            }
        };
        for (QAction *action : menuBar()->actions())
            if (action->menu()) {
                QString title = action->text();
                title.remove(QLatin1Char('&'));
                collect(action->menu(), title);
            }
        for (int i = 0; i < tree->topLevelItemCount(); ++i)
            tree->topLevelItem(i)->setExpanded(true);
        if (tree->topLevelItemCount() > 0)
            tree->setCurrentItem(tree->topLevelItem(0));

        connect(filter, &QLineEdit::textChanged, &dialog,
                [tree](const QString &needle) {
            for (int i = 0; i < tree->topLevelItemCount(); ++i) {
                QTreeWidgetItem *category = tree->topLevelItem(i);
                bool categoryVisible = category->text(0).contains(needle, Qt::CaseInsensitive);
                int visibleChildren = 0;
                for (int childIndex = 0; childIndex < category->childCount(); ++childIndex) {
                    QTreeWidgetItem *child = category->child(childIndex);
                    bool matches = categoryVisible;
                    for (int column = 0; column < 4 && !matches; ++column)
                        matches = child->text(column).contains(needle, Qt::CaseInsensitive);
                    child->setHidden(!matches);
                    if (matches)
                        ++visibleChildren;
                }
                category->setHidden(visibleChildren == 0 && !categoryVisible);
            }
        });
        auto *focusSearch = new QShortcut(QKeySequence(QStringLiteral("Ctrl+F")), &dialog);
        connect(focusSearch, &QShortcut::activated, filter,
                [filter] { filter->setFocus(); filter->selectAll(); });
        filter->setFocus();
        dialog.exec();
    }

private:
    QAction *mkAction(const QString &text,
                      const QKeySequence &shortcut = QKeySequence())
    {
        auto *act = new QAction(text, this);
        act->setShortcut(shortcut);
        QString tooltip = text;
        const QString key = shortcut.toString(QKeySequence::PortableText);
        if (!key.isEmpty())
            tooltip += QStringLiteral(" (%1)").arg(key);
        act->setToolTip(tooltip);
        act->setStatusTip(tooltip);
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
        const bool processRunning = running
            || (runProc && runProc->state() != QProcess::NotRunning);
        const bool groupRunning = runStopPid > 0 && runGroupExists(runStopPid);
        const bool busy = processRunning || groupRunning || runStopRequested;
        if (actRun) actRun->setEnabled(runEnabled && !busy);
        if (actRunStop) {
            actRunStop->setEnabled((processRunning || groupRunning)
                                   && !runStopRequested);
        }
    }

    void runWineCompat(const QStringList &arguments)
    {
        const QString launcher = QStandardPaths::findExecutable(
            QStringLiteral("npplx-notepadpp"));
        if (launcher.isEmpty()) {
            statusBar()->showMessage(I18n::t(
                "Notepad++-Launcher wurde nicht gefunden. Bitte NppLX neu installieren."),
                10000);
            return;
        }
        if (!QProcess::startDetached(launcher, arguments)) {
            statusBar()->showMessage(I18n::t(
                "Wine-Prozess konnte nicht gestartet werden."), 10000);
            return;
        }
        statusBar()->showMessage(I18n::t(
            "Wine-Prozess wurde gestartet. Details stehen im Wine-Log."), 6000);
    }

    // Quote a string for safe use inside a POSIX shell command
    // (single quotes; embedded single quotes become '"'"').
    static QString shQuote(const QString &s)
    {
        QString r(s);
        r.replace(QLatin1Char('\''), QStringLiteral("'\"'\"'"));
        return QLatin1Char('\'') + r + QLatin1Char('\'');
    }

    // Build the inner shell command for the isolated temporary buffer copy.
    // Every interpolation is quoted; Java class names are validated in runCurrent().
    QString buildInnerCommand(const npplx::LangDef &def, const QString &file,
                              const QString &workDir, bool inContainer)
    {
        const QString f = shQuote(inContainer
            ? QStringLiteral("/work/") + QFileInfo(file).fileName()
            : file);
        const QString cmd = QLatin1String(def.runCmd);
        const QString outputDir = inContainer ? QStringLiteral("/work") : workDir;
        switch (def.run) {
        case npplx::RunMode::Direct:
        case npplx::RunMode::Shell:
            return QStringLiteral("%1 %2").arg(cmd, f);
        case npplx::RunMode::C: {
            const QString binary = shQuote(outputDir + QStringLiteral("/a.out"));
            return QStringLiteral("gcc -O2 %1 -o %2 && %2").arg(f, binary);
        }
        case npplx::RunMode::Cpp: {
            const QString binary = shQuote(outputDir + QStringLiteral("/a.out"));
            return QStringLiteral("g++ -O2 -std=c++17 %1 -o %2 && %2").arg(f, binary);
        }
        case npplx::RunMode::Java: {
            const QString cls = shQuote(QFileInfo(file).completeBaseName());
            const QString dir = shQuote(outputDir);
            return QStringLiteral("javac -d %2 %1 && java -cp %2 %3")
                .arg(f, dir, cls);
        }
        default:
            return QString();
        }
    }

    void runCurrent()
    {
        if (!runEnabled) {
            statusBar()->showMessage(I18n::t(
                "Code-Ausführung ist deaktiviert. Bitte unter "
                "'Ausführen -> Code-Ausführung erlauben' einschalten."), 6000);
            return;
        }
        Editor *ed = currentEditor();
        if (!ed)
            return;
        const npplx::LangDef *def = npplx::findByName(ed->lang);
        if (!def || def->run == npplx::RunMode::None) {
            statusBar()->showMessage(I18n::t(
                "Für diese Sprache ist keine Ausführung definiert."), 5000);
            return;
        }
        if (runBusy()) {
            statusBar()->showMessage(
                I18n::t(QStringLiteral("Es läuft bereits eine Ausführung.")), 4000);
            return;
        }

        QString base;
        if (ed->filepath.isEmpty()) {
            const QStringList extensions = QString::fromLatin1(def->exts).split(
                QLatin1Char(','), Qt::SkipEmptyParts);
            const QString extension = extensions.isEmpty()
                ? QStringLiteral("txt") : extensions.first().trimmed();
            base = QStringLiteral("%1.%2")
                       .arg(def->run == npplx::RunMode::Java
                                ? QStringLiteral("Main") : QStringLiteral("main"),
                            extension);
        } else {
            base = QFileInfo(ed->filepath).fileName();
        }
        if (def->run == npplx::RunMode::Java) {
            const QString className = QFileInfo(base).completeBaseName();
            static const QRegularExpression validClass(
                QStringLiteral("^[A-Za-z_$][A-Za-z0-9_$]*$"));
            if (!validClass.match(className).hasMatch()) {
                statusBar()->showMessage(I18n::t(
                    "Java-Dateiname ungültig: Der Dateiname muss einem gültigen "
                    "Klassennamen entsprechen (z. B. Main.java)."), 10000);
                return;
            }
            base = className + QStringLiteral(".java");
        }

        const bool useContainer = runContainer;
        if (useContainer
            && QStandardPaths::findExecutable(QStringLiteral("docker")).isEmpty()) {
            statusBar()->showMessage(I18n::t(
                "Docker wurde nicht gefunden. Ausführung abgebrochen; es findet "
                "kein automatischer Wechsel zur lokalen Ausführung statt."), 10000);
            return;
        }

        runUsingContainer = false;
        runContainerName.clear();
        runTempDir = std::make_unique<QTemporaryDir>(
            QDir::temp().filePath(QStringLiteral("npplx-run-XXXXXX")));
        runTempDir->setAutoRemove(true);
        if (!runTempDir->isValid()) {
            runTempDir.reset();
            statusBar()->showMessage(I18n::t(
                "Temporäres Verzeichnis konnte nicht angelegt werden."), 6000);
            return;
        }
        const QString workDir = runTempDir->path();
        const QString file = workDir + QLatin1Char('/') + base;
        QFile input(file);
        bool inputOk = input.open(QIODevice::WriteOnly | QIODevice::Truncate);
        const QByteArray data = ed->text().toUtf8();
        if (inputOk) {
            inputOk = input.write(data) == data.size() && input.flush();
        }
        if (!inputOk) {
            statusBar()->showMessage(
                I18n::t(QStringLiteral("Temporäre Datei nicht schreibbar: %1"))
                    .arg(input.errorString()), 8000);
            input.close();
            runTempDir.reset();
            return;
        }
        input.close();

        QString program;
        QStringList args;
        if (useContainer) {
            const QString inner = buildInnerCommand(*def, file, workDir, true);
            runUsingContainer = true;
            runContainerName = QStringLiteral("npplx-%1")
                .arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
            program = QStringLiteral("docker");
            args = {QStringLiteral("run"), QStringLiteral("--rm"), QStringLiteral("-i"),
                    QStringLiteral("--name"), runContainerName,
                    QStringLiteral("--pull=never"),
                    QStringLiteral("--network"), QStringLiteral("none"),
                    QStringLiteral("--user"),
                    QStringLiteral("%1:%2").arg(::getuid()).arg(::getgid()),
                    QStringLiteral("--memory"), QStringLiteral("512m"),
                    QStringLiteral("--cpus"), QStringLiteral("1"),
                    QStringLiteral("--pids-limit=256"),
                    QStringLiteral("--cap-drop=ALL"),
                    QStringLiteral("--security-opt=no-new-privileges"),
                    QStringLiteral("-v"), QStringLiteral("%1:/work").arg(workDir),
                    QStringLiteral("-w"), QStringLiteral("/work"),
                    QLatin1String(def->image),
                    QStringLiteral("sh"), QStringLiteral("-c"), inner};
        } else if (def->run == npplx::RunMode::Direct
                   || def->run == npplx::RunMode::Shell) {
            QStringList parts = QProcess::splitCommand(
                QString::fromLatin1(def->runCmd));
            if (parts.isEmpty()) {
                statusBar()->showMessage(I18n::t(
                    "Kein Interpreter konfiguriert."), 5000);
                runTempDir.reset();
                return;
            }
            program = parts.takeFirst();
            args = parts;
            args.append(file);
        } else {
            const QString inner = buildInnerCommand(*def, file, workDir, false);
            program = QStringLiteral("/bin/sh");
            args = {QStringLiteral("-c"), inner};
        }

        if (!dockOut->isVisible())
            dockOut->setVisible(true);
        outView->clear();
        appendOutput(QStringLiteral("$ %1 %2\n\n").arg(program, args.join(QLatin1Char(' '))),
                     roleColor("keyword", themeByKey(themeKey)));
        if (outHeader)
            outHeader->setText(I18n::t(QStringLiteral("Ausgabe: %1 (%2)"))
                .arg(QLatin1String(def->name),
                     useContainer ? I18n::t(QStringLiteral("Docker-Container"))
                                  : I18n::t(QStringLiteral("lokal, isolierte Pufferkopie"))));

        if (!runProc) {
            runProc = new QProcess(this);
#ifdef Q_OS_UNIX
            runProc->setChildProcessModifier([] { (void)::setpgid(0, 0); });
#endif
            connect(runProc, &QProcess::started, this, [this] {
                runStopPid = runProc->processId();
            });
            connect(runProc, &QProcess::readyReadStandardOutput, this, [this]{
                appendOutput(QString::fromUtf8(runProc->readAllStandardOutput()));
            });
            connect(runProc, &QProcess::readyReadStandardError, this, [this]{
                appendOutput(QString::fromUtf8(runProc->readAllStandardError()),
                             roleColor("error", themeByKey(themeKey)));
            });
            connect(runProc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
                    this, [this](int code, QProcess::ExitStatus){
                runTimer->stop();
                appendOutput(I18n::t(QStringLiteral("\n[ Prozess beendet, Exit-Code %1 ]\n"))
                             .arg(code), (code == 0
                                 ? roleColor("number", dark)
                                 : roleColor("error", dark)));
                if (runStopRequested)
                    return;
                if (runGroupExists(runStopPid)) {
                    stopRun();
                    return;
                }
                runStopPid = 0;
                runUsingContainer = false;
                runContainerName.clear();
                setRunUi(false);
            });
            connect(runProc, &QProcess::errorOccurred, this,
                    [this](QProcess::ProcessError){
                runTimer->stop();
                appendOutput(I18n::t(QStringLiteral("\n[ Fehler: %1 ]\n"))
                             .arg(runProc->errorString()), roleColor("error", dark));
                if (runStopRequested)
                    return;
                if (runGroupExists(runStopPid)) {
                    stopRun();
                    return;
                }
                runStopPid = 0;
                if (runUsingContainer && !runContainerName.isEmpty()) {
                    (void)QProcess::startDetached(
                        QStringLiteral("docker"),
                        {QStringLiteral("rm"), QStringLiteral("-f"), runContainerName});
                }
                runUsingContainer = false;
                runContainerName.clear();
                setRunUi(false);
            });
        }
        runProc->setWorkingDirectory(workDir);
        setRunUi(true);
        runTimer->start();
        runProc->start(program, args);
        statusBar()->showMessage(I18n::t(QStringLiteral("Ausführen: %1")).arg(base), 5000);
    }

#ifdef Q_OS_UNIX
    static bool runGroupExists(qint64 pid)
    {
        if (pid <= 0)
            return false;
        if (::kill(-static_cast<pid_t>(pid), 0) == 0)
            return true;
        return errno == EPERM;
    }
#else
    static bool runGroupExists(qint64)
    {
        return false;
    }
#endif

    bool runBusy() const
    {
        return runStopRequested
            || (runProc && runProc->state() != QProcess::NotRunning)
            || runGroupExists(runStopPid);
    }

    void finishRunStop(bool stillBusy)
    {
        runStopTimer->stop();
        appendOutput(I18n::t(QStringLiteral("\n[ abgebrochen ]\n")),
                     roleColor("error", dark));
        runStopRequested = false;
        runStopKillSent = false;
        // Never retain a PGID after polling stops: the OS may reuse it.
        runStopPid = 0;
        runUsingContainer = false;
        runContainerName.clear();
        setRunUi(false);
        if (stillBusy) {
            closeAfterRunStop = false;
            closeSaveApproved = false;
            closeApprovedHashes.clear();
            statusBar()->showMessage(I18n::t(
                "Warnung: Einzelne Kindprozesse konnten nicht beendet werden."), 10000);
            return;
        }
        if (closeAfterRunStop) {
            closeAfterRunStop = false;
            QTimer::singleShot(0, this, [this] { close(); });
        }
    }

    void pollRunStop()
    {
        if (!runStopRequested) {
            runStopTimer->stop();
            return;
        }
        const bool processRunning = runProc
            && runProc->state() != QProcess::NotRunning;
        const bool groupRunning = runGroupExists(runStopPid);
        const qint64 elapsed = runStopElapsed.elapsed();
        if (!runStopKillSent && elapsed >= 400) {
            if (processRunning || groupRunning) {
#ifdef Q_OS_UNIX
                if (runStopPid > 0)
                    (void)::kill(-static_cast<pid_t>(runStopPid), SIGKILL);
#endif
                if (processRunning)
                    runProc->kill();
            }
            runStopKillSent = true;
        }
        const bool stopped = !processRunning && !groupRunning;
        if (stopped || elapsed >= 1400)
            finishRunStop(!stopped);
    }

    void stopRun()
    {
        runTimer->stop();
        if (runStopRequested)
            return;
        const bool processRunning = runProc
            && runProc->state() != QProcess::NotRunning;
        const bool groupRunning = runGroupExists(runStopPid);
        if (!processRunning && !groupRunning) {
            runStopPid = 0;
            runUsingContainer = false;
            runContainerName.clear();
            setRunUi(false);
            return;
        }

        runStopRequested = true;
        runStopKillSent = false;
        if (processRunning)
            runStopPid = runProc->processId();
        runStopElapsed.start();
        setRunUi(true);
        if (runUsingContainer && !runContainerName.isEmpty()) {
            (void)QProcess::startDetached(
                QStringLiteral("docker"),
                {QStringLiteral("rm"), QStringLiteral("-f"), runContainerName});
        }
#ifdef Q_OS_UNIX
        if (runStopPid > 0)
            (void)::kill(-static_cast<pid_t>(runStopPid), SIGTERM);
        else if (processRunning)
            runProc->terminate();
#else
        if (processRunning)
            runProc->terminate();
#endif
        runStopTimer->start();
    }

    void buildMenus()
    {
        QMenuBar *bar = menuBar();

        // -- File ---------------------------------------------------------------
        QMenu *menuFile = bar->addMenu(I18n::t(QStringLiteral("Datei")));

        QAction *actNew = mkAction(I18n::t(QStringLiteral("Neu")), QKeySequence::New);
        connect(actNew, &QAction::triggered, this, [this]{ newDocument(); });
        actNew->setIcon(QIcon::fromTheme(QStringLiteral("document-new"),
            style()->standardIcon(QStyle::SP_FileIcon)));

        QAction *actOpen = mkAction(I18n::t(QStringLiteral("Öffnen ...")), QKeySequence::Open);
        connect(actOpen, &QAction::triggered, this, [this]{ openFilesDialog(); });
        actOpen->setIcon(QIcon::fromTheme(QStringLiteral("document-open"),
            style()->standardIcon(QStyle::SP_DirOpenIcon)));

        recentMenu = menuFile->addMenu(I18n::t(QStringLiteral("Zuletzt geöffnet")));

        QAction *actSave = mkAction(I18n::t(QStringLiteral("Speichern")), QKeySequence::Save);
        connect(actSave, &QAction::triggered, this, [this]{ saveCurrent(); });
        actSave->setIcon(QIcon::fromTheme(QStringLiteral("document-save"),
            style()->standardIcon(QStyle::SP_DialogSaveButton)));

        QAction *actSaveAs = mkAction(I18n::t(QStringLiteral("Speichern unter ...")),
                                      QKeySequence(QStringLiteral("Ctrl+Alt+S")));
        connect(actSaveAs, &QAction::triggered, this, [this]{ saveCurrentAs(); });

        QAction *actSaveAll = mkAction(I18n::t(QStringLiteral("Alle speichern")),
                                       QKeySequence(QStringLiteral("Ctrl+Shift+S")));
        connect(actSaveAll, &QAction::triggered, this, [this]{ saveAll(); });
        actSaveAll->setIcon(QIcon::fromTheme(QStringLiteral("document-save-all"),
            style()->standardIcon(QStyle::SP_DialogSaveButton)));

        QAction *actExportPdf =
            mkAction(I18n::t(QStringLiteral("Als PDF exportieren ...")));
        connect(actExportPdf, &QAction::triggered, this, [this]{ exportPdf(); });
        actExportPdf->setIcon(style()->standardIcon(QStyle::SP_DialogSaveButton));

        QAction *actPrint = mkAction(I18n::t(QStringLiteral("Drucken ...")),
                                     QKeySequence::Print);
        connect(actPrint, &QAction::triggered, this, [this]{ printDocument(); });

        QAction *actClose = mkAction(I18n::t(QStringLiteral("Schließen")),
                                      QKeySequence(QStringLiteral("Ctrl+W")));
        connect(actClose, &QAction::triggered, this,
                [this]{ closeTab(tabs->currentIndex()); });

        QAction *actCloseAll = mkAction(I18n::t(QStringLiteral("Alle schließen")),
                                        QKeySequence(QStringLiteral("Ctrl+Shift+W")));
        connect(actCloseAll, &QAction::triggered, this, [this]{ closeAll(); });

        QAction *actQuit = mkAction(I18n::t(QStringLiteral("Beenden")),
                                     QKeySequence(QStringLiteral("Alt+F4")));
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
        QAction *actReopen = mkAction(
            I18n::t(QStringLiteral("Geschlossenen Tab wiederherstellen")),
            QKeySequence(QStringLiteral("Ctrl+Shift+T")));
        connect(actReopen, &QAction::triggered, this, [this]{ reopenClosedTab(); });
        menuFile->addAction(actReopen);
        QAction *actReload = mkAction(
            I18n::t(QStringLiteral("Neu laden")),
            QKeySequence(QStringLiteral("Ctrl+Alt+R")));
        connect(actReload, &QAction::triggered, this, [this]{ reloadCurrentFile(); });
        menuFile->addAction(actReload);
        QAction *actCloseOthers = menuFile->addAction(
            I18n::t(QStringLiteral("Alle anderen Tabs schliessen")));
        connect(actCloseOthers, &QAction::triggered, this, [this]{
            Editor *cur = currentEditor();
            for (int i = tabs->count() - 1; i >= 0; --i) {
                if (tabs->widget(i) != cur) {
                    if (!closeTab(i))
                        break;
                }
            }
        });
        actReadOnly = menuFile->addAction(
            I18n::t(QStringLiteral("Schreibschutz umschalten")));
        actReadOnly->setCheckable(true);
        actReadOnly->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+R")));
        connect(actReadOnly, &QAction::toggled, this, [this](bool on){
            if (Editor *ed = currentEditor())
                ed->setReadOnly(on);
        });
        QAction *actOpenFolder = menuFile->addAction(
            I18n::t(QStringLiteral("Enthaltenden Ordner öffnen")));
        connect(actOpenFolder, &QAction::triggered, this, [this]{
            if (Editor *ed = currentEditor(); ed && !ed->filepath.isEmpty())
                QDesktopServices::openUrl(QUrl::fromLocalFile(
                    QFileInfo(ed->filepath).absolutePath()));
        });
        QAction *actCopyPath = menuFile->addAction(
            I18n::t(QStringLiteral("Dateipfad kopieren")));
        connect(actCopyPath, &QAction::triggered, this, [this]{
            if (Editor *ed = currentEditor(); ed && !ed->filepath.isEmpty()) {
                QApplication::clipboard()->setText(ed->filepath);
                statusBar()->showMessage(I18n::t(QStringLiteral("Pfad kopiert.")), 3000);
            }
        });
        menuFile->addSeparator();
        menuFile->addAction(actQuit);

        // -- Edit ------------------------------------------------------------------
        QMenu *menuEdit = bar->addMenu(I18n::t(QStringLiteral("Bearbeiten")));
        struct EditOp {
            QString label;
            void (QsciScintilla::*member)();
            QKeySequence shortcut;
        };
        const QVector<EditOp> editOps = {
            {I18n::t(QStringLiteral("Rückgängig")),  &QsciScintilla::undo, QKeySequence::Undo},
            {I18n::t(QStringLiteral("Wiederholen")), &QsciScintilla::redo, QKeySequence::Redo},
            {I18n::t(QStringLiteral("Ausschneiden")), &QsciScintilla::cut,  QKeySequence::Cut},
            {I18n::t(QStringLiteral("Kopieren")),    &QsciScintilla::copy, QKeySequence::Copy},
            {I18n::t(QStringLiteral("Einfügen")),    &QsciScintilla::paste, QKeySequence::Paste},
        };
        for (const EditOp &op : editOps) {
            QAction *act = menuEdit->addAction(op.label);
            act->setShortcut(op.shortcut);
            connect(act, &QAction::triggered, this, [this, member = op.member]{
                QWidget *fw = QApplication::focusWidget();
                if (auto *le = qobject_cast<QLineEdit *>(fw)) {
                    if (member == &QsciScintilla::undo) le->undo();
                    else if (member == &QsciScintilla::redo) le->redo();
                    else if (member == &QsciScintilla::cut) le->cut();
                    else if (member == &QsciScintilla::copy) le->copy();
                    else if (member == &QsciScintilla::paste) le->paste();
                    return;
                }
                if (auto *pte = qobject_cast<QPlainTextEdit *>(fw)) {
                    if (member == &QsciScintilla::undo) pte->undo();
                    else if (member == &QsciScintilla::redo) pte->redo();
                    else if (member == &QsciScintilla::cut) pte->cut();
                    else if (member == &QsciScintilla::copy) pte->copy();
                    else if (member == &QsciScintilla::paste) pte->paste();
                    return;
                }
                if (auto *te = qobject_cast<QTextEdit *>(fw)) {
                    if (member == &QsciScintilla::undo) te->undo();
                    else if (member == &QsciScintilla::redo) te->redo();
                    else if (member == &QsciScintilla::cut) te->cut();
                    else if (member == &QsciScintilla::copy) te->copy();
                    else if (member == &QsciScintilla::paste) te->paste();
                    return;
                }
                if (Editor *ed = currentEditor())
                    (ed->*member)();
            });
        }
        menuEdit->addSeparator();
        QAction *actAll = menuEdit->addAction(I18n::t(QStringLiteral("Alles auswählen")));
        actAll->setShortcut(QKeySequence(QStringLiteral("Ctrl+A")));
        connect(actAll, &QAction::triggered, this, [this]{
            QWidget *fw = QApplication::focusWidget();
            if (auto *le = qobject_cast<QLineEdit *>(fw)) { le->selectAll(); return; }
            if (auto *pte = qobject_cast<QPlainTextEdit *>(fw)) { pte->selectAll(); return; }
            if (auto *te = qobject_cast<QTextEdit *>(fw)) { te->selectAll(); return; }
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
            menuEdit->addMenu(I18n::t(QStringLiteral("Zeilenoperationen")));
        addSimple(menuLines, I18n::t(QStringLiteral("Zeile duplizieren")),
                  QStringLiteral("Ctrl+D"), &MainWindow::duplicateLine);
        addSimple(menuLines, I18n::t(QStringLiteral("Zeile löschen")),
                  QStringLiteral("Ctrl+L"), &MainWindow::deleteLine);
        addSimple(menuLines, I18n::t(QStringLiteral("Zeile nach oben verschieben")),
                  QStringLiteral("Ctrl+Shift+Up"), &MainWindow::moveLineUp);
        addSimple(menuLines, I18n::t(QStringLiteral("Zeile nach unten verschieben")),
                  QStringLiteral("Ctrl+Shift+Down"), &MainWindow::moveLineDown);
        menuLines->addSeparator();
        addSimple(menuLines, I18n::t(QStringLiteral("Zeilen aufsteigend sortieren")),
                  QString(), &MainWindow::sortLinesAsc);
        addSimple(menuLines, I18n::t(QStringLiteral("Zeilen absteigend sortieren")),
                  QString(), &MainWindow::sortLinesDesc);
        addSimple(menuLines, I18n::t(QStringLiteral("Doppelte Zeilen entfernen")),
                  QString(), &MainWindow::uniqueLines);
        menuLines->addSeparator();
        addSimple(menuLines,
                  I18n::t(QStringLiteral("Nachfolgende Leerzeichen entfernen")),
                  QString(), &MainWindow::trimTrailing);
        addSimple(menuLines,
                  I18n::t(QStringLiteral("Leerzeichen an beiden Enden entfernen")),
                  QString(), &MainWindow::trimBoth);
        menuLines->addSeparator();
        addSimple(menuLines, I18n::t(QStringLiteral("Leerzeilen entfernen")),
                  QString(), &MainWindow::removeEmptyLines);
        addSimple(menuLines, I18n::t(QStringLiteral("Leerzeilen mit Leerzeichen entfernen")),
                  QString(), &MainWindow::removeBlankLines);
        addSimple(menuLines, I18n::t(QStringLiteral("Zeilen nummerieren")),
                  QString(), &MainWindow::numberLines);
        addSimple(menuLines, I18n::t(QStringLiteral("Zeilen verbinden")),
                  QStringLiteral("Ctrl+J"), &MainWindow::joinLines);

        QMenu *menuCase =
            menuEdit->addMenu(I18n::t(QStringLiteral("Groß-/Kleinschreibung")));
        addSimple(menuCase, I18n::t(QStringLiteral("GROSSBUCHSTABEN")),
                  QStringLiteral("Ctrl+Shift+U"), &MainWindow::upperCase);
        addSimple(menuCase, I18n::t(QStringLiteral("Kleinbuchstaben")),
                  QStringLiteral("Ctrl+U"), &MainWindow::lowerCase);
        addSimple(menuCase, I18n::t(QStringLiteral("Titelschreibweise")),
                  QString(), &MainWindow::titleCase);
        addSimple(menuCase, I18n::t(QStringLiteral("Satzanfang/groß, Rest klein")),
                  QString(), &MainWindow::sentenceCase);
        addSimple(menuCase, I18n::t(QStringLiteral("GROSS/klein umkehren")),
                  QString(), &MainWindow::invertCase);

        menuEdit->addSeparator();
        QMenu *menuIndent = menuEdit->addMenu(I18n::t(QStringLiteral("Einzug")));
        // no window shortcuts here: Tab/Shift+Tab must reach the editor
        // (QsciScintilla handles indent/outdent natively)
        addSimple(menuIndent, I18n::t(QStringLiteral("Auswahl einrücken")),
                  QString(), &MainWindow::indentSelection);
        addSimple(menuIndent, I18n::t(QStringLiteral("Auswahl ausrücken")),
                  QString(), &MainWindow::outdentSelection);

        menuEdit->addSeparator();
        QAction *actComment = mkAction(
            I18n::t(QStringLiteral("Zeilenkommentar umschalten")),
            QKeySequence(QStringLiteral("Ctrl+Q")));
        actComment->setShortcuts({QKeySequence(QStringLiteral("Ctrl+Q")),
                                  QKeySequence(QStringLiteral("Ctrl+/"))});
        connect(actComment, &QAction::triggered, this,
                [this]{ toggleLineComment(); });
        menuEdit->addAction(actComment);
        QAction *actBlockComment = mkAction(
            I18n::t(QStringLiteral("Blockkommentar umschalten")),
            QKeySequence(QStringLiteral("Ctrl+Shift+Q")));
        actBlockComment->setShortcuts({QKeySequence(QStringLiteral("Ctrl+Shift+Q")),
                                       QKeySequence(QStringLiteral("Ctrl+Shift+/"))});
        connect(actBlockComment, &QAction::triggered, this,
                [this]{ toggleBlockComment(); });
        menuEdit->addAction(actBlockComment);

        menuEdit->addSeparator();
        QMenu *menuTools = menuEdit->addMenu(I18n::t(QStringLiteral("Werkzeuge")));
        auto addTool = [&](const QString &label, const QString &kind) {
            QAction *a = menuTools->addAction(label);
            connect(a, &QAction::triggered, this, [this, kind]{ applyTextTool(kind); });
        };
        addTool(I18n::t(QStringLiteral("JSON formatieren")), QStringLiteral("json_pretty"));
        addTool(I18n::t(QStringLiteral("JSON komprimieren")), QStringLiteral("json_minify"));
        menuTools->addSeparator();
        addTool(I18n::t(QStringLiteral("Base64 kodieren")), QStringLiteral("b64_enc"));
        addTool(I18n::t(QStringLiteral("Base64 dekodieren")), QStringLiteral("b64_dec"));
        addTool(I18n::t(QStringLiteral("URL kodieren")), QStringLiteral("url_enc"));
        addTool(I18n::t(QStringLiteral("URL dekodieren")), QStringLiteral("url_dec"));
        menuTools->addSeparator();
        addTool(I18n::t(QStringLiteral("SHA-256 kopieren")), QStringLiteral("sha256"));
        addTool(I18n::t(QStringLiteral("Zeilen umkehren")), QStringLiteral("reverse_lines"));
        addTool(I18n::t(QStringLiteral("Nach Zeilenlänge sortieren")), QStringLiteral("sort_len"));
        addTool(I18n::t(QStringLiteral("ANSI-Codes entfernen")), QStringLiteral("strip_ansi"));

        // -- Search -----------------------------------------------------------------
        QMenu *menuSearch = bar->addMenu(I18n::t(QStringLiteral("Suche")));
        QAction *actFind = menuSearch->addAction(I18n::t(QStringLiteral("Suchen ...")));
        actFind->setShortcut(QKeySequence(QStringLiteral("Ctrl+F")));
        connect(actFind, &QAction::triggered, this, [this]{ showFindDialog(); });
        actFind->setIcon(QIcon::fromTheme(QStringLiteral("edit-find"),
            style()->standardIcon(QStyle::SP_FileDialogContentsView)));

        QAction *actFindNext = menuSearch->addAction(I18n::t(QStringLiteral("Weitersuchen")));
        actFindNext->setShortcut(QKeySequence(QStringLiteral("F3")));
        connect(actFindNext, &QAction::triggered, this, [this]{ findStep(false); });

        QAction *actFindPrev = menuSearch->addAction(I18n::t(QStringLiteral("Rückwärts suchen")));
        actFindPrev->setShortcut(QKeySequence(QStringLiteral("Shift+F3")));
        connect(actFindPrev, &QAction::triggered, this, [this]{ findStep(true); });

        QAction *actReplace = menuSearch->addAction(I18n::t(QStringLiteral("Ersetzen ...")));
        actReplace->setShortcut(QKeySequence(QStringLiteral("Ctrl+H")));
        connect(actReplace, &QAction::triggered, this, [this]{ showFindDialog(); });
        actReplace->setIcon(QIcon::fromTheme(QStringLiteral("edit-find-replace"),
            style()->standardIcon(QStyle::SP_BrowserReload)));

        menuSearch->addSeparator();
        QAction *actGoto = menuSearch->addAction(I18n::t(QStringLiteral("Gehe zu Zeile ...")));
        actGoto->setShortcut(QKeySequence(QStringLiteral("Ctrl+G")));
        connect(actGoto, &QAction::triggered, this, [this]{ gotoLine(); });

        menuSearch->addSeparator();
        QAction *actFindAll =
            menuSearch->addAction(I18n::t(QStringLiteral("Alle suchen ...")));
        connect(actFindAll, &QAction::triggered, this,
                [this]{ findAllInDocument(); });

        QAction *actInFiles =
            menuSearch->addAction(I18n::t(QStringLiteral("In Dateien suchen ...")));
        actInFiles->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+F")));
        connect(actInFiles, &QAction::triggered, this,
                [this]{ findInFiles(); });

        menuSearch->addSeparator();
        QMenu *menuBookmarks =
            menuSearch->addMenu(I18n::t(QStringLiteral("Lesezeichen")));
        QAction *actBmToggle = menuBookmarks->addAction(
            I18n::t(QStringLiteral("Lesezeichen umschalten")));
        actBmToggle->setShortcut(QKeySequence(QStringLiteral("Ctrl+F2")));
        connect(actBmToggle, &QAction::triggered, this,
                [this]{ toggleBookmarkCurrent(); });
        QAction *actBmNext = menuBookmarks->addAction(
            I18n::t(QStringLiteral("Nächstes Lesezeichen")));
        actBmNext->setShortcut(QKeySequence(QStringLiteral("F2")));
        connect(actBmNext, &QAction::triggered, this,
                [this]{ gotoBookmark(true); });
        QAction *actBmPrev = menuBookmarks->addAction(
            I18n::t(QStringLiteral("Vorheriges Lesezeichen")));
        actBmPrev->setShortcut(QKeySequence(QStringLiteral("Shift+F2")));
        connect(actBmPrev, &QAction::triggered, this,
                [this]{ gotoBookmark(false); });
        QAction *actBmClear = menuBookmarks->addAction(
            I18n::t(QStringLiteral("Alle Lesezeichen löschen")));
        connect(actBmClear, &QAction::triggered, this,
                [this]{ clearBookmarks(); });
        menuBookmarks->addSeparator();
        connect(menuBookmarks->addAction(I18n::t(QStringLiteral("Markierte Zeilen kopieren"))),
                &QAction::triggered, this, [this]{ bookmarkLinesOp(QStringLiteral("copy")); });
        connect(menuBookmarks->addAction(I18n::t(QStringLiteral("Markierte Zeilen ausschneiden"))),
                &QAction::triggered, this, [this]{ bookmarkLinesOp(QStringLiteral("cut")); });
        connect(menuBookmarks->addAction(I18n::t(QStringLiteral("Markierte Zeilen löschen"))),
                &QAction::triggered, this, [this]{ bookmarkLinesOp(QStringLiteral("del_marked")); });
        connect(menuBookmarks->addAction(I18n::t(QStringLiteral("Nicht markierte Zeilen löschen"))),
                &QAction::triggered, this, [this]{ bookmarkLinesOp(QStringLiteral("del_unmarked")); });
        connect(menuBookmarks->addAction(I18n::t(QStringLiteral("Lesezeichen umkehren"))),
                &QAction::triggered, this, [this]{ bookmarkLinesOp(QStringLiteral("invert")); });

        QMenu *menuTokens = menuSearch->addMenu(I18n::t(QStringLiteral("Token hervorheben")));
        for (int i = 0; i < 5; ++i) {
            connect(menuTokens->addAction(I18n::t(QStringLiteral("Stil %1 anwenden")).arg(i + 1)),
                    &QAction::triggered, this, [this, i]{ applyStyleToken(i); });
        }
        menuTokens->addSeparator();
        connect(menuTokens->addAction(I18n::t(QStringLiteral("Alle Hervorhebungen entfernen"))),
                &QAction::triggered, this, [this]{ clearStyleTokens(); });

        menuSearch->addSeparator();
        QAction *actSelNext = menuSearch->addAction(
            I18n::t(QStringLiteral("Nächstes Vorkommen markieren")));
        actSelNext->setShortcut(QKeySequence(QStringLiteral("Alt+D")));
        connect(actSelNext, &QAction::triggered, this, [this]{ selectNextOccurrence(); });
        QAction *actSelAll = menuSearch->addAction(
            I18n::t(QStringLiteral("Alle Vorkommen markieren")));
        actSelAll->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+L")));
        connect(actSelAll, &QAction::triggered, this, [this]{ selectAllOccurrences(); });
        QAction *actCompare = menuSearch->addAction(
            I18n::t(QStringLiteral("Dokumente vergleichen ...")));
        actCompare->setShortcut(QKeySequence(QStringLiteral("Alt+Shift+D")));
        connect(actCompare, &QAction::triggered, this, [this]{ compareDocumentsDialog(); });
        menuSearch->addSeparator();
        QAction *actStats =
            menuSearch->addAction(I18n::t(QStringLiteral("Dokumentstatistik ...")));
        connect(actStats, &QAction::triggered, this,
                [this]{ documentStats(); });

        // -- View --------------------------------------------------------------------
        QMenu *menuView = bar->addMenu(I18n::t(QStringLiteral("Ansicht")));

        QAction *actCommandPalette = menuView->addAction(
            I18n::t(QStringLiteral("Befehlspalette ...")));
        actCommandPalette->setShortcut(QKeySequence(QStringLiteral("Ctrl+K")));
        connect(actCommandPalette, &QAction::triggered, this,
                [this]{ showCommandPalette(); });
        menuView->addSeparator();

        QAction *actZoomIn = menuView->addAction(I18n::t(QStringLiteral("Vergrößern")));
        actZoomIn->setShortcuts({QKeySequence(QStringLiteral("Ctrl++")),
                                 QKeySequence(QStringLiteral("Ctrl+="))});
        connect(actZoomIn, &QAction::triggered, this, [this]{ zoom(1); });

        QAction *actZoomOut = menuView->addAction(I18n::t(QStringLiteral("Verkleinern")));
        actZoomOut->setShortcut(QKeySequence(QStringLiteral("Ctrl+-")));
        connect(actZoomOut, &QAction::triggered, this, [this]{ zoom(-1); });

        QAction *actZoomReset = menuView->addAction(I18n::t(QStringLiteral("Zoom zurücksetzen")));
        actZoomReset->setShortcut(QKeySequence(QStringLiteral("Ctrl+0")));
        connect(actZoomReset, &QAction::triggered, this, [this]{ zoom(0, true); });

        QMenu *menuFold = menuView->addMenu(I18n::t(QStringLiteral("Code-Faltung")));
        QAction *actFoldAll = menuFold->addAction(I18n::t(QStringLiteral("Alles einklappen")));
        actFoldAll->setShortcut(QKeySequence(QStringLiteral("Ctrl+Alt+F")));
        connect(actFoldAll, &QAction::triggered, this, [this]{ foldAllLines(true); });
        QAction *actUnfoldAll = menuFold->addAction(I18n::t(QStringLiteral("Alles ausklappen")));
        actUnfoldAll->setShortcut(QKeySequence(QStringLiteral("Ctrl+Alt+U")));
        connect(actUnfoldAll, &QAction::triggered, this, [this]{ foldAllLines(false); });

        menuView->addSeparator();

        QAction *actMdDockAction =
            menuView->addAction(I18n::t(QStringLiteral("Markdown-Ansicht")));
        actMdDockAction->setCheckable(true);
        actMdDockAction->setChecked(false);
        actMdDockAction->setShortcut(QKeySequence(QStringLiteral("F9")));
        actMdDock = actMdDockAction;
        connect(actMdDockAction, &QAction::toggled, this, [this](bool on){
            mdDockUserClosed = !on;
            if (dockMd->isVisible() != on) {
                const QSignalBlocker guard(dockMd);
                dockMd->setVisible(on);
            }
            if (on)
                renderMd();
        });

        actSymbolsDock = menuView->addAction(I18n::t(QStringLiteral("Funktionsliste")));
        actSymbolsDock->setCheckable(true);
        actSymbolsDock->setChecked(false);
        actSymbolsDock->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+J")));
        actMapDock = menuView->addAction(I18n::t(QStringLiteral("Dokumentenübersicht")));
        actMapDock->setCheckable(true);
        actMapDock->setChecked(false);
        actMapDock->setShortcut(QKeySequence(QStringLiteral("Ctrl+Alt+M")));
        connect(actMapDock, &QAction::toggled, this, [this](bool on) {
            if (dockMap && dockMap->isVisible() != on) {
                const QSignalBlocker b(dockMap);
                dockMap->setVisible(on);
            }
            if (on && mapWidget)
                mapWidget->update();
        });
        actSplitView = menuView->addAction(I18n::t(QStringLiteral("Geteilte Ansicht")));
        actSplitView->setCheckable(true);
        actSplitView->setChecked(false);
        actSplitView->setShortcut(QKeySequence(QStringLiteral("F8")));
        connect(actSplitView, &QAction::toggled, this, [this](bool on) { toggleSplitView(on); });
        connect(actSymbolsDock, &QAction::toggled, this, [this](bool on) {
            if (dockSymbols && dockSymbols->isVisible() != on)
                dockSymbols->setVisible(on);
            if (on)
                refreshSymbols();
        });

        QAction *actFullScreenFull =
            menuView->addAction(I18n::t(QStringLiteral("Vollbild")));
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
            menuView->addAction(I18n::t(QStringLiteral("Immer im Vordergrund")));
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

        QAction *actLineno = menuView->addAction(I18n::t(QStringLiteral("Zeilennummern")));
        actLineno->setCheckable(true);
        actLineno->setChecked(flagLineno);
        connect(actLineno, &QAction::toggled, this, [this](bool on){
            flagLineno = on;
            for (Editor *ed : editors)
                updateLineNumberMargin(ed);
        });

        QAction *actWrap = menuView->addAction(I18n::t(QStringLiteral("Zeilenumbruch")));
        actWrap->setCheckable(true);
        actWrap->setChecked(flagWrap);
        connect(actWrap, &QAction::toggled, this, [this](bool on){
            flagWrap = on;
            for (Editor *ed : editors)
                ed->setWrapMode(on ? QsciScintilla::WrapWord
                                   : QsciScintilla::WrapNone);
        });

        QAction *actWs = menuView->addAction(I18n::t(QStringLiteral("Leerzeichen anzeigen")));
        actWs->setCheckable(true);
        actWs->setChecked(flagWs);
        connect(actWs, &QAction::toggled, this, [this](bool on){
            flagWs = on;
            for (Editor *ed : editors)
                ed->SendScintilla(QsciScintillaBase::SCI_SETVIEWWS, on ? 1 : 0);
        });

        QAction *actGuides = menuView->addAction(I18n::t(QStringLiteral("Einrückungshilfen")));
        actGuides->setCheckable(true);
        actGuides->setChecked(flagGuides);
        connect(actGuides, &QAction::toggled, this, [this](bool on){
            flagGuides = on;
            for (Editor *ed : editors)
                ed->SendScintilla(
                    QsciScintillaBase::SCI_SETINDENTATIONGUIDES, on ? 3 : 0);
        });

        menuView->addSeparator();

        QMenu *menuTheme = menuView->addMenu(I18n::t(QStringLiteral("Design")));
        auto *themeGroup = new QActionGroup(this);
        for (const Theme &th : themes()) {
            QAction *act = themeGroup->addAction(I18n::t(QLatin1String(th.label)));
            act->setCheckable(true);
            act->setChecked(themeKey == QLatin1String(th.key));
            connect(act, &QAction::triggered, this,
                    [this, key = QLatin1String(th.key)]{ setTheme(key); });
            menuTheme->addAction(act);
        }

        // Language menu generated from the central registry, grouped by
        // category submenus so that 100+ entries stay navigable.
        QMenu *menuLang = menuView->addMenu(I18n::t("Programmiersprache"));
        auto *langGroup = new QActionGroup(this);
        QAction *actPlain = langGroup->addAction(I18n::t(QStringLiteral("Normaltext")));
        actPlain->setCheckable(true);
        actPlain->setChecked(true);
        actPlain->setProperty("lang", QString());
        languageActions.append(actPlain);
        connect(actPlain, &QAction::triggered, this, [this]{
            if (Editor *ed = currentEditor())
                applyLexer(ed, QString());
        });
        menuLang->addAction(actPlain);
        menuLang->addSeparator();
        for (const char *cat : npplx::categories()) {
            QMenu *sub = menuLang->addMenu(I18n::t(cat));
            for (const npplx::LangDef &d : npplx::languages()) {
                if (qstrcmp(d.category, cat) != 0)
                    continue;
                const QString name = QLatin1String(d.name);
                QAction *act = langGroup->addAction(name);
                act->setCheckable(true);
                act->setProperty("lang", name);
                languageActions.append(act);
                connect(act, &QAction::triggered, this, [this, name]{
                    if (Editor *ed = currentEditor())
                        applyLexer(ed, name);
                });
                sub->addAction(act);
            }
        }

        // -- Run -------------------------------------------------------------------
        QMenu *menuRun = bar->addMenu(I18n::t(QStringLiteral("Ausführen")));
        actRun = menuRun->addAction(I18n::t(QStringLiteral("Ausführen")));
        actRun->setShortcut(QKeySequence(QStringLiteral("F5")));
        actRun->setToolTip(I18n::t(QStringLiteral("Ausführen"))
                           + QStringLiteral(" (F5)"));
        actRun->setStatusTip(actRun->toolTip());
        actRun->setIcon(style()->standardIcon(QStyle::SP_MediaPlay));
        connect(actRun, &QAction::triggered, this, [this]{ runCurrent(); });

        actRunStop = menuRun->addAction(I18n::t(QStringLiteral("Ausführung stoppen")));
        actRunStop->setShortcut(QKeySequence(QStringLiteral("Shift+F5")));
        actRunStop->setToolTip(I18n::t(QStringLiteral("Ausführung stoppen"))
                               + QStringLiteral(" (Shift+F5)"));
        actRunStop->setStatusTip(actRunStop->toolTip());
        actRunStop->setIcon(style()->standardIcon(QStyle::SP_MediaStop));
        connect(actRunStop, &QAction::triggered, this, [this]{ stopRun(); });

        menuRun->addSeparator();
        actRunEnabled = menuRun->addAction(
            I18n::t(QStringLiteral("Code-Ausführung erlauben (opt-in)")));
        actRunEnabled->setCheckable(true);
        actRunEnabled->setChecked(runEnabled);
        connect(actRunEnabled, &QAction::toggled, this, [this](bool on){
            runEnabled = on;
            settings.setValue(QStringLiteral("run/enabled"), on);
            setRunUi(runProc && runProc->state() != QProcess::NotRunning);
            statusBar()->showMessage(on
                ? I18n::t(QStringLiteral("Code-Ausführung aktiviert."))
                : I18n::t(QStringLiteral("Code-Ausführung deaktiviert.")), 4000);
        });
        actRunContainer = menuRun->addAction(
            I18n::t(QStringLiteral("In Docker-Container ausführen (erfordert Docker)"))
            + QStringLiteral(" [")
            + I18n::t(QStringLiteral("experimentell"))
            + QStringLiteral("]"));
        actRunContainer->setCheckable(true);
        actRunContainer->setChecked(runContainer);
        connect(actRunContainer, &QAction::toggled, this, [this](bool on){
            runContainer = on;
            settings.setValue(QStringLiteral("run/container"), on);
        });
        menuRun->addSeparator();
        QAction *actOutDock = menuRun->addAction(I18n::t(QStringLiteral("Ausgabe-Panel anzeigen")));
        actOutDock->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+O")));
        connect(actOutDock, &QAction::triggered, this, [this]{
            dockOut->setVisible(true);
        });
        setRunUi(false);

        // -- Encoding & line endings ----------------------------------------------
        QMenu *menuEnc = bar->addMenu(I18n::t(QStringLiteral("Codierung")));
        auto *encGroup = new QActionGroup(this);
        const QVector<QPair<QString, QString>> encEntries = {
            {QStringLiteral("utf-8"),     QStringLiteral("UTF-8")},
            {QStringLiteral("utf-8-bom"), I18n::t(QStringLiteral("UTF-8 mit BOM"))},
            {QStringLiteral("utf-16-le"), I18n::t(QStringLiteral("UTF-16 LE mit BOM"))},
            {QStringLiteral("utf-16-be"), I18n::t(QStringLiteral("UTF-16 BE mit BOM"))},
            {QStringLiteral("utf-32-le"), QStringLiteral("UTF-32 LE mit BOM")},
            {QStringLiteral("utf-32-be"), QStringLiteral("UTF-32 BE mit BOM")},
            {QStringLiteral("ansi"),      QStringLiteral("ANSI (ISO-8859-1)")},
        };
        for (const auto &entry : encEntries) {
            QAction *act = encGroup->addAction(entry.second);
            act->setCheckable(true);
            act->setProperty("encoding", entry.first);
            encodingActions.append(act);
            connect(act, &QAction::triggered, this, [this, key = entry.first]{
                if (Editor *ed = currentEditor()) {
                    if (ed->encoding != key) {
                        ed->encoding = key;
                        ed->setModified(true);
                    }
                    syncEditorActions();
                    if (dockSymbols && !dockSymbols->isHidden())
            refreshSymbols();
        updateStatus();
                }
            });
            menuEnc->addAction(act);
        }

        QMenu *menuEol = bar->addMenu(I18n::t(QStringLiteral("Zeilenende")));
        auto *eolGroup = new QActionGroup(this);
        const QVector<QPair<QsciScintilla::EolMode, QString>> eolEntries = {
            {QsciScintilla::EolUnix,    QStringLiteral("Unix (LF)")},
            {QsciScintilla::EolWindows, QStringLiteral("Windows (CRLF)")},
            {QsciScintilla::EolMac,    I18n::t(QStringLiteral("Klassisches Mac (CR)"))},
        };
        for (const auto &entry : eolEntries) {
            QAction *act = eolGroup->addAction(entry.second);
            act->setCheckable(true);
            act->setProperty("eol", static_cast<int>(entry.first));
            eolActions.append(act);
            connect(act, &QAction::triggered, this,
                    [this, mode = entry.first]{
                        if (Editor *ed = currentEditor()) {
                            if (ed->eolMode() == mode) {
                                syncEditorActions();
                                if (dockSymbols && !dockSymbols->isHidden())
            refreshSymbols();
        updateStatus();
                                return;
                            }
                            ed->convertEols(mode);
                            ed->setEolMode(mode);
                            ed->setModified(true);
                            syncEditorActions();
                            if (dockSymbols && !dockSymbols->isHidden())
            refreshSymbols();
        updateStatus();
                        }
                    });
            menuEol->addAction(act);
        }

        // -- UI language packs -------------------------------------------------------
        QMenu *menuLanguage = bar->addMenu(I18n::t("Sprache"));
        QAction *actLanguageChoose = menuLanguage->addAction(
            I18n::t(QStringLiteral("Sprache auswählen ...")));
        connect(actLanguageChoose, &QAction::triggered, this,
                [this]{ showLanguageDialog(); });
        menuLanguage->addSeparator();
        QAction *actLanguageFolder = menuLanguage->addAction(
            I18n::t("Sprachpaket-Ordner öffnen"));
        connect(actLanguageFolder, &QAction::triggered, this, [this] {
            const QString path = QStandardPaths::writableLocation(
                QStandardPaths::AppDataLocation) + QStringLiteral("/i18n");
            QDir().mkpath(path);
            QDesktopServices::openUrl(QUrl::fromLocalFile(path));
            statusBar()->showMessage(
                QStringLiteral("%1: %2").arg(I18n::t("JSON-Sprachpakete ablegen unter"), path),
                10000);
        });

        // -- Original Notepad++ plugins in an isolated Wine process -----------------
        QMenu *menuWine = bar->addMenu(QStringLiteral("Notepad++ (Wine)"));
        QAction *actWineSetup = menuWine->addAction(
            I18n::t(QStringLiteral("Wine-Kompatibilität einrichten")));
        connect(actWineSetup, &QAction::triggered, this,
                [this] { runWineCompat({QStringLiteral("setup")}); });
        QAction *actWineStart = menuWine->addAction(
            I18n::t(QStringLiteral("Notepad++ mit Wine starten")));
        connect(actWineStart, &QAction::triggered, this,
                [this] { runWineCompat({QStringLiteral("launch")}); });
        QAction *actAmbienceSetup = menuWine->addAction(
            I18n::t(QStringLiteral("NppAmbience (Konsales) einrichten")));
        connect(actAmbienceSetup, &QAction::triggered, this,
                [this] { runWineCompat({QStringLiteral("setup-ambience")}); });
        QAction *actAmbienceStart = menuWine->addAction(
            I18n::t(QStringLiteral("NppAmbience (Konsales) starten")));
        connect(actAmbienceStart, &QAction::triggered, this,
                [this] { runWineCompat({QStringLiteral("launch")}); });
        QAction *actWinePlugin = menuWine->addAction(
            I18n::t(QStringLiteral("Notepad++-DLL-Plugin installieren ...")));
        connect(actWinePlugin, &QAction::triggered, this, [this] {
            const QString path = QFileDialog::getOpenFileName(
                this, I18n::t(QStringLiteral("Notepad++-DLL-Plugin installieren ...")),
                QDir::homePath(), QStringLiteral("Windows DLL (*.dll)"));
            if (path.isEmpty())
                return;
            const QMessageBox::StandardButton answer = QMessageBox::warning(
                this, I18n::t(QStringLiteral("Notepad++-DLL-Plugin installieren ...")),
                I18n::t(QStringLiteral(
                    "Wine-Plugins führen nativen Windows-Code mit deinen Benutzerrechten aus "
                    "und können auf dein Linux-Benutzerdateisystem zugreifen. "
                    "Installiere nur vertrauenswürdige DLLs.")),
                QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel);
            if (answer == QMessageBox::Yes)
                runWineCompat({QStringLiteral("install-plugin"), path});
        });
        QAction *actWinePlugins = menuWine->addAction(
            I18n::t(QStringLiteral("Notepad++-Plugin-Ordner öffnen")));
        connect(actWinePlugins, &QAction::triggered, this,
                [this] { runWineCompat({QStringLiteral("open-plugins")}); });

        // -- Makro (v1.8.0) ---------------------------------------------------------
        QMenu *menuMacro = bar->addMenu(I18n::t(QStringLiteral("Makro")));
        actMacroRecord = menuMacro->addAction(I18n::t(QStringLiteral("Aufnahme starten")));
        actMacroRecord->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+M")));
        connect(actMacroRecord, &QAction::triggered, this, [this]{ toggleMacroRecord(); });
        QAction *actMacroPlay = menuMacro->addAction(I18n::t(QStringLiteral("Makro abspielen")));
        actMacroPlay->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+P")));
        connect(actMacroPlay, &QAction::triggered, this, [this]{ playMacro(1); });
        QAction *actMacroMulti = menuMacro->addAction(I18n::t(QStringLiteral("Makro mehrfach ausführen ...")));
        connect(actMacroMulti, &QAction::triggered, this, [this] {
            if (macroSteps.isEmpty()) {
                statusBar()->showMessage(I18n::t(QStringLiteral("Kein Makro aufgenommen.")), 3000);
                return;
            }
            bool ok = false;
            const int n = QInputDialog::getInt(this, I18n::t(QStringLiteral("Makro mehrfach ausführen")),
                                               I18n::t(QStringLiteral("Wiederholungen:")), 5, 1, 1000, 1, &ok);
            if (ok)
                playMacro(n);
        });

        // -- Help --------------------------------------------------------------------
        QMenu *menuHelp = bar->addMenu(I18n::t("Hilfe"));
        QAction *actManual = menuHelp->addAction(I18n::t("Bedienungsanleitung"));
        actManual->setShortcut(QKeySequence(QStringLiteral("F1")));
        actManual->setToolTip(I18n::t("Öffnet das durchsuchbare Handbuch mit allen Funktionen und Tastenkürzeln."));
        connect(actManual, &QAction::triggered, this, [this]{ showManual(); });
        QAction *actAbout = menuHelp->addAction(I18n::t(QStringLiteral("Über NppLX")));
        connect(actAbout, &QAction::triggered, this, [this]{
            QMessageBox::about(this, I18n::t(QStringLiteral("Über NppLX")),
                I18n::t(
                    "NppLX %1 ist ein Tabbed-Texteditor im Stil von Notepad++ für Linux.\n\n"
                    "Syntax-Highlighting für %2 Sprachen, optionaler Code-Runner "
                    "(lokal oder im Docker-Container), erweiterte Suche/Ersetzen, "
                    "Markdown-Vorschau, PDF-Export u.v.m.\n\n"
                    "Editor-Komponente: Scintilla (QScintilla), UI-Framework: Qt.\n\n"
                    "Lizenz: GNU General Public License, Version 3 oder später "
                    "(GPL-3.0-or-later). Unabhängige Neuimplementierung; "
                    "kein Bestandteil von Notepad++ und von dessen Herstellern "
                    "nicht unterstützt.")
                    .arg(QString::fromLatin1(NPPLX_VERSION))
                    .arg(npplx::languages().size()));
        });

        // -- Toolbar --------------------------------------------------------------------
        QToolBar *toolbar = addToolBar(I18n::t(QStringLiteral("Haupt-Symbolleiste")));
        mainToolBar = toolbar;
        toolbar->setObjectName(QStringLiteral("mainToolBar"));
        toolbar->setAccessibleName(I18n::t(QStringLiteral("Haupt-Symbolleiste")));
        toolbar->setMovable(false);
        toolbar->setFloatable(false);
        toolbar->setContextMenuPolicy(Qt::PreventContextMenu);
        toolbar->setMinimumHeight(34);
        toolbar->setMaximumHeight(38);
        toolbar->setIconSize(QSize(16, 16));
        toolbar->setToolButtonStyle(Qt::ToolButtonIconOnly);
        const auto addToolAction = [this, toolbar](QAction *action, ToolbarIcon icon) {
            action->setProperty("toolbarIcon", static_cast<int>(icon));
            toolbarIconActions.append(action);
            toolbar->addAction(action);
        };
        addToolAction(actNew, ToolbarIcon::New);
        addToolAction(actOpen, ToolbarIcon::Open);
        addToolAction(actSave, ToolbarIcon::Save);
        addToolAction(actSaveAll, ToolbarIcon::SaveAll);
        toolbar->addSeparator();
        addToolAction(actFind, ToolbarIcon::Find);
        addToolAction(actReplace, ToolbarIcon::Replace);
        toolbar->addSeparator();
        if (actMdDock)
            addToolAction(actMdDock, ToolbarIcon::Markdown);
        runToolbarSeparator = toolbar->addSeparator();
        addToolAction(actRun, ToolbarIcon::Run);
        addToolAction(actRunStop, ToolbarIcon::Stop);
        applyToolbarIcons();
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
    setWindowTitle(I18n::t(QStringLiteral("Suchen / Ersetzen")));
    setModal(false);
    setMinimumWidth(560);

    auto *layout = new QGridLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(8);
    editFind = new QLineEdit(this);
    editFind->setPlaceholderText(I18n::t(QStringLiteral("Suchen nach")));
    editReplace = new QLineEdit(this);
    editReplace->setPlaceholderText(I18n::t(QStringLiteral("Ersetzen mit")));
    layout->addWidget(new QLabel(I18n::t(QStringLiteral("Suchen:")), this), 0, 0);
    layout->addWidget(editFind, 0, 1);
    layout->addWidget(new QLabel(I18n::t(QStringLiteral("Ersetzen:")), this), 1, 0);
    layout->addWidget(editReplace, 1, 1);

    checkCase = new QCheckBox(I18n::t(QStringLiteral("Groß-/Kleinschreibung")), this);
    checkWord = new QCheckBox(I18n::t(QStringLiteral("Ganzes Wort")), this);
    checkRegex = new QCheckBox(I18n::t(QStringLiteral("Regulärer Ausdruck")), this);
    checkHighlight = new QCheckBox(I18n::t(QStringLiteral("Alle Treffer markieren")), this);
    checkSelection = new QCheckBox(I18n::t(QStringLiteral("Nur in Auswahl")), this);
    auto *options = new QHBoxLayout;
    options->setSpacing(16);
    options->addWidget(checkCase);
    options->addWidget(checkWord);
    options->addWidget(checkRegex);
    auto *options2 = new QHBoxLayout;
    options2->setSpacing(16);
    options2->addWidget(checkHighlight);
    options2->addWidget(checkSelection);
    labelCount = new QLabel(this);
    options2->addWidget(labelCount, 1);
    layout->addLayout(options, 2, 0, 1, 2);
    layout->addLayout(options2, 3, 0, 1, 2);

    auto *btnNext = new QPushButton(I18n::t(QStringLiteral("Weitersuchen")), this);
    auto *btnPrev = new QPushButton(I18n::t(QStringLiteral("Rückwärts")), this);
    auto *btnReplace = new QPushButton(I18n::t(QStringLiteral("Ersetzen")), this);
    auto *btnReplaceNext = new QPushButton(I18n::t(QStringLiteral("Ersetzen & weiter")), this);
    auto *btnReplaceAll = new QPushButton(I18n::t(QStringLiteral("Alle ersetzen")), this);
    auto *btnCount = new QPushButton(I18n::t(QStringLiteral("Zählen")), this);
    auto *btnClose = new QPushButton(I18n::t(QStringLiteral("Schließen")), this);

    auto *buttons = new QHBoxLayout;
    buttons->setSpacing(8);
    buttons->addWidget(btnNext);
    buttons->addWidget(btnPrev);
    buttons->addWidget(btnReplace);
    buttons->addWidget(btnReplaceNext);
    auto *buttons2 = new QHBoxLayout;
    buttons2->setSpacing(8);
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

    liveTimer = new QTimer(this);
    liveTimer->setSingleShot(true);
    liveTimer->setInterval(120);
    connect(liveTimer, &QTimer::timeout, this, [this] {
        if (isVisible())
            refreshLiveResults();
    });

    // Live updates share one debounced search for highlighting and counting.
    for (QCheckBox *cb : {checkCase, checkWord, checkRegex,
                          checkHighlight, checkSelection}) {
        connect(cb, &QCheckBox::toggled, this, [this]{
            invalidateRegexCache();
            liveTimer->start();
            saveOpts();
        });
    }
    connect(editFind, &QLineEdit::textChanged, this, [this]{
        invalidateRegexCache();
        liveTimer->start();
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
    refreshLiveResults();
}

void FindReplaceDialog::updateCount()
{
    refreshLiveResults(true);
}

void FindReplaceDialog::refreshLiveResults(bool exhaustive)
{
    if (liveTimer)
        liveTimer->stop();
    Editor *ed = main->currentEditor();
    if (!ed || editFind->text().isEmpty()) {
        if (ed) {
            main->highlightMatches(ed, QString(), false, false, false, false);
        }
        main->lastSearchResult = RegexRunResult::Completed;
        labelCount->setText(I18n::t(QStringLiteral("0 Treffer")));
        return;
    }
    int count = 0;
    const long documentBytes = ed->SendScintilla(QsciScintillaBase::SCI_GETLENGTH);
    if (!exhaustive && documentBytes > LiveSearchMaxDocumentBytes) {
        main->highlightMatches(ed, QString(), false, false, false, false);
        main->lastSearchResult = RegexRunResult::Completed;
        const QString message = I18n::t(
            QStringLiteral("Live-Suche > 1 MiB deaktiviert"));
        labelCount->setText(message);
        main->statusBar()->showMessage(message, 6000);
        return;
    }
    const bool highlight = checkHighlight->isChecked()
                           && documentBytes <= LiveIndicatorMaxDocumentBytes;
    const RegexRunResult result = main->highlightMatches(
        ed, editFind->text(), checkRegex->isChecked(), checkCase->isChecked(),
        checkWord->isChecked(), highlight, &count,
        exhaustive ? RegexTimeBudgetMs : LiveSearchTimeBudgetMs,
        exhaustive ? RegexResultLimit : LiveSearchResultLimit);
    labelCount->setText(I18n::t(QStringLiteral("%1 Treffer")).arg(count));
    if (result != RegexRunResult::Completed) {
        main->reportRegexResult(result,
            buildSearchPattern(editFind->text(), checkCase->isChecked(),
                               checkRegex->isChecked(), checkWord->isChecked()));
    } else if (checkHighlight->isChecked()
               && documentBytes > LiveIndicatorMaxDocumentBytes) {
        main->statusBar()->showMessage(I18n::t(QStringLiteral(
            "Trefferhighlight ist für Dateien über 256 KiB deaktiviert.")), 6000);
    } else if (checkHighlight->isChecked() && count > LiveIndicatorLimit) {
        main->statusBar()->showMessage(
            I18n::t(QStringLiteral("Trefferlimit %1 erreicht")).arg(LiveIndicatorLimit),
            6000);
    }
}

bool FindReplaceDialog::findFromRegex(bool backward, long rangeStart,
                                      long rangeEnd, long next)
{
    Editor *ed = main->currentEditor();
    if (!ed)
        return false;
    const QRegularExpression regex = buildSearchPattern(
        editFind->text(), checkCase->isChecked(), true, checkWord->isChecked());
    if (!regex.isValid()) {
        main->reportRegexResult(RegexRunResult::InvalidPattern, regex);
        return false;
    }

    auto selectBytes = [&](long matchStart, long matchEnd) {
        ed->SendScintilla(QsciScintillaBase::SCI_SETSELECTIONSTART, matchStart);
        ed->SendScintilla(QsciScintillaBase::SCI_SETSELECTIONEND, matchEnd);
        ed->SendScintilla(QsciScintillaBase::SCI_SETCURRENTPOS, matchEnd);
        lastMatchStart = matchStart;
        lastMatchEnd = matchEnd;
        const int line = static_cast<int>(ed->SendScintilla(
            QsciScintillaBase::SCI_LINEFROMPOSITION, matchStart));
        ed->ensureLineVisible(line);
        if (!isVisible())
            ed->setFocus();
        return true;
    };
    auto noMatch = [&] {
        main->statusBar()->showMessage(
            I18n::t(QStringLiteral("Keine weiteren Treffer.")), 4000);
        return false;
    };

    const bool cacheHit = regexCacheEditor == ed
        && regexCachePattern == regex.pattern()
        && regexCacheCaseSensitive == checkCase->isChecked()
        && regexCacheRangeStart == rangeStart
        && regexCacheRangeEnd == rangeEnd;
    if (!cacheHit) {
        invalidateRegexCache();
        const QString text = ed->text();
        const int rangeStartUtf16 = utf16PositionForByte(text, rangeStart);
        const int rangeEndUtf16 = utf16PositionForByte(text, rangeEnd);
        const int nextUtf16 = utf16PositionForByte(text, next);
        const QString subject = text.mid(rangeStartUtf16,
                                         rangeEndUtf16 - rangeStartUtf16);
        const int nextOffset = qBound(0, nextUtf16 - rangeStartUtf16, subject.size());

        QVector<CachedRegexMatch> matches;
        Utf16ByteMapper cacheMapper(subject, rangeStart);
        const RegexRunResult cacheResult = forEachRegexMatch(
            regex, subject, [&](const QRegularExpressionMatch &match) {
                const auto positions = cacheMapper.mapMatch(
                    match.capturedStart(), match.capturedLength());
                matches.append({positions.first, positions.second});
            });
        if (cacheResult == RegexRunResult::Completed) {
            regexCacheEditor = ed;
            regexCachePattern = regex.pattern();
            regexCacheCaseSensitive = checkCase->isChecked();
            regexCacheRangeStart = rangeStart;
            regexCacheRangeEnd = rangeEnd;
            regexCacheMatches = std::move(matches);
        } else {
            // A bounded direct pass preserves useful behavior for huge match
            // sets without caching an incomplete result. Backward direct search
            // keeps the last eligible match instead of returning the first one.
            QRegularExpressionMatch selectedMatch;
            bool found = false;
            RegexRunResult directResult = RegexRunResult::Completed;
            if (backward) {
                directResult = forEachRegexMatch(
                    regex, subject, [&](const QRegularExpressionMatch &match) {
                        const int start = match.capturedStart();
                        const int end = start + match.capturedLength();
                        if (start > nextOffset)
                            return false;
                        if (end <= nextOffset) {
                            selectedMatch = match;
                            found = true;
                        }
                        return true;
                    });
            } else {
                directResult = forEachRegexMatch(
                    regex, subject, [&](const QRegularExpressionMatch &match) {
                        selectedMatch = match;
                        found = true;
                        return false;
                    }, nextOffset);
            }
            if (directResult != RegexRunResult::Completed) {
                main->reportRegexResult(directResult, regex);
                return false;
            }
            if (!found)
                return noMatch();
            Utf16ByteMapper directMapper(subject, rangeStart);
            const auto positions = directMapper.mapMatch(
                selectedMatch.capturedStart(), selectedMatch.capturedLength());
            return selectBytes(positions.first, positions.second);
        }
    }

    const CachedRegexMatch *selected = nullptr;
    if (backward) {
        const auto it = std::upper_bound(
            regexCacheMatches.cbegin(), regexCacheMatches.cend(), next,
            [](long position, const CachedRegexMatch &match) {
                return position < match.end;
            });
        if (it != regexCacheMatches.cbegin())
            selected = &*(it - 1);
    } else {
        const auto it = std::lower_bound(
            regexCacheMatches.cbegin(), regexCacheMatches.cend(), next,
            [](const CachedRegexMatch &match, long position) {
                return match.start < position;
            });
        if (it != regexCacheMatches.cend())
            selected = &*it;
    }
    return selected ? selectBytes(selected->start, selected->end) : noMatch();
}

bool FindReplaceDialog::findFrom(bool backward)
{
    Editor *ed = main->currentEditor();
    if (!ed || editFind->text().isEmpty())
        return false;

    const bool hasSelection = ed->hasSelectedText();
    const long currentPos = ed->SendScintilla(
        QsciScintillaBase::SCI_GETCURRENTPOS);
    const long currentSelStart = hasSelection
        ? ed->SendScintilla(QsciScintillaBase::SCI_GETSELECTIONSTART) : currentPos;
    const long currentSelEnd = hasSelection
        ? ed->SendScintilla(QsciScintillaBase::SCI_GETSELECTIONEND) : currentPos;
    const long documentLength = ed->SendScintilla(
        QsciScintillaBase::SCI_GETLENGTH);
    long rangeStart = 0, rangeEnd = documentLength;
    bool newRange = false;

    if (checkSelection->isChecked()) {
        const bool isLastMatch = hasSelection
            && currentSelStart == lastMatchStart && currentSelEnd == lastMatchEnd;
        if (selectionEditor != ed || selectionStart < 0
            || (hasSelection && !isLastMatch)) {
            if (!hasSelection) {
                main->statusBar()->showMessage(
                    I18n::t(QStringLiteral("Bitte zuerst einen Textbereich auswählen.")), 5000);
                return false;
            }
            selectionEditor = ed;
            selectionStart = currentSelStart;
            selectionEnd = currentSelEnd;
            newRange = true;
        }
        rangeStart = selectionStart;
        rangeEnd = selectionEnd;
    } else {
        selectionEditor = nullptr;
        selectionStart = selectionEnd = -1;
    }

    long next = hasSelection
        ? (backward ? currentSelStart : currentSelEnd) : currentPos;
    if (newRange)
        next = backward ? rangeEnd : rangeStart;
    if (!hasSelection && lastMatchStart >= 0
        && lastMatchStart == lastMatchEnd && currentPos == lastMatchStart) {
        const bool atBoundary = backward ? currentPos <= rangeStart
                                         : currentPos >= rangeEnd;
        long advanced = currentPos;
        if (!atBoundary) {
            advanced = ed->SendScintilla(
                QsciScintillaBase::SCI_POSITIONRELATIVE,
                currentPos, backward ? -1L : 1L);
        }
        if (atBoundary || advanced == currentPos
            || (backward ? advanced >= currentPos : advanced <= currentPos)
            || advanced < rangeStart || advanced > rangeEnd) {
            main->statusBar()->showMessage(
                I18n::t(QStringLiteral("Keine weiteren Treffer.")), 4000);
            return false;
        }
        next = advanced;
    }
    if (next < rangeStart || next > rangeEnd)
        next = backward ? rangeEnd : rangeStart;
    if (checkRegex->isChecked())
        return findFromRegex(backward, rangeStart, rangeEnd, next);

    const long oldFlags = ed->SendScintilla(
        QsciScintillaBase::SCI_GETSEARCHFLAGS);
    const long oldTargetStart = ed->SendScintilla(
        QsciScintillaBase::SCI_GETTARGETSTART);
    const long oldTargetEnd = ed->SendScintilla(
        QsciScintillaBase::SCI_GETTARGETEND);
    struct Restore {
        Editor *ed;
        long flags, start, end;
        ~Restore() {
            ed->SendScintilla(QsciScintillaBase::SCI_SETSEARCHFLAGS, flags);
            ed->SendScintilla(QsciScintillaBase::SCI_SETTARGETSTART, start);
            ed->SendScintilla(QsciScintillaBase::SCI_SETTARGETEND, end);
        }
    } restore{ed, oldFlags, oldTargetStart, oldTargetEnd};

    long flags = checkCase->isChecked() ? QsciScintillaBase::SCFIND_MATCHCASE : 0;
    if (checkWord->isChecked())
        flags |= QsciScintillaBase::SCFIND_WHOLEWORD;
    ed->SendScintilla(QsciScintillaBase::SCI_SETSEARCHFLAGS, flags);
    ed->SendScintilla(QsciScintillaBase::SCI_SETTARGETSTART, next);
    ed->SendScintilla(QsciScintillaBase::SCI_SETTARGETEND,
                      backward ? rangeStart : rangeEnd);
    const QByteArray needle = editFind->text().toUtf8();
    const long found = ed->SendScintilla(
        QsciScintillaBase::SCI_SEARCHINTARGET,
        static_cast<uintptr_t>(needle.size()), needle.constData());
    if (found < 0) {
        main->statusBar()->showMessage(
            I18n::t(QStringLiteral("Keine weiteren Treffer.")), 4000);
        return false;
    }
    const long targetStart = ed->SendScintilla(
        QsciScintillaBase::SCI_GETTARGETSTART);
    const long targetEnd = ed->SendScintilla(
        QsciScintillaBase::SCI_GETTARGETEND);
    const long matchStart = qMin(targetStart, targetEnd);
    const long matchEnd = qMax(targetStart, targetEnd);
    if (matchStart < rangeStart || matchEnd > rangeEnd) {
        main->statusBar()->showMessage(
            I18n::t(QStringLiteral("Keine weiteren Treffer.")), 4000);
        return false;
    }

    ed->SendScintilla(QsciScintillaBase::SCI_SETSELECTIONSTART, matchStart);
    ed->SendScintilla(QsciScintillaBase::SCI_SETSELECTIONEND, matchEnd);
    // Keep the anchor at matchStart and the cursor at matchEnd. Moving the
    // cursor to matchStart here would collapse the selection on backward searches.
    ed->SendScintilla(QsciScintillaBase::SCI_SETCURRENTPOS, matchEnd);
    lastMatchStart = matchStart;
    lastMatchEnd = matchEnd;
    const int line = static_cast<int>(ed->SendScintilla(
        QsciScintillaBase::SCI_LINEFROMPOSITION, matchStart));
    ed->ensureLineVisible(line);
    // Keep focus in the Find dialog when it is visible so repeated Enter
    // presses step through matches instead of inserting a newline into text.
    if (!isVisible())
        ed->setFocus();
    return true;
}

bool FindReplaceDialog::selectionIsMatch(Editor *ed)
{
    if (!ed || !ed->hasSelectedText() || editFind->text().isEmpty())
        return false;
    const long selectionStartPos = ed->SendScintilla(
        QsciScintillaBase::SCI_GETSELECTIONSTART);
    const long selectionEndPos = ed->SendScintilla(
        QsciScintillaBase::SCI_GETSELECTIONEND);
    if (checkRegex->isChecked()) {
        // Match against full document text so lookarounds, ^/$, and \b see real context.
        const QString fullText = ed->text();
        const int startUtf16 = utf16PositionForByte(fullText, selectionStartPos);
        const int endUtf16 = utf16PositionForByte(fullText, selectionEndPos);
        const QRegularExpression regex = buildSearchPattern(
            editFind->text(), checkCase->isChecked(), true, checkWord->isChecked());
        const QRegularExpressionMatch match = regex.match(
            fullText, startUtf16, QRegularExpression::NormalMatch,
            QRegularExpression::AnchorAtOffsetMatchOption);
        if (!match.isValid()) {
            main->reportRegexResult(RegexRunResult::LimitReached, regex);
            return false;
        }
        return match.hasMatch() && match.capturedStart() == startUtf16
               && match.capturedEnd() == endUtf16;
    }
    const long oldFlags = ed->SendScintilla(
        QsciScintillaBase::SCI_GETSEARCHFLAGS);
    const long oldTargetStart = ed->SendScintilla(
        QsciScintillaBase::SCI_GETTARGETSTART);
    const long oldTargetEnd = ed->SendScintilla(
        QsciScintillaBase::SCI_GETTARGETEND);
    long flags = checkCase->isChecked() ? QsciScintillaBase::SCFIND_MATCHCASE : 0;
    if (checkWord->isChecked())
        flags |= QsciScintillaBase::SCFIND_WHOLEWORD;
    ed->SendScintilla(QsciScintillaBase::SCI_SETSEARCHFLAGS, flags);
    ed->SendScintilla(QsciScintillaBase::SCI_SETTARGETSTART, selectionStartPos);
    ed->SendScintilla(QsciScintillaBase::SCI_SETTARGETEND, selectionEndPos);
    const QByteArray needle = editFind->text().toUtf8();
    const long found = ed->SendScintilla(
        QsciScintillaBase::SCI_SEARCHINTARGET,
        static_cast<uintptr_t>(needle.size()), needle.constData());
    const long targetStart = ed->SendScintilla(
        QsciScintillaBase::SCI_GETTARGETSTART);
    const long targetEnd = ed->SendScintilla(
        QsciScintillaBase::SCI_GETTARGETEND);
    ed->SendScintilla(QsciScintillaBase::SCI_SETSEARCHFLAGS, oldFlags);
    ed->SendScintilla(QsciScintillaBase::SCI_SETTARGETSTART, oldTargetStart);
    ed->SendScintilla(QsciScintillaBase::SCI_SETTARGETEND, oldTargetEnd);
    return found >= 0 && qMin(targetStart, targetEnd) == selectionStartPos
           && qMax(targetStart, targetEnd) == selectionEndPos;
}

void FindReplaceDialog::replaceOne()
{
    Editor *ed = main->currentEditor();
    if (!ed || ed->isReadOnly())
        return;
    if (!selectionIsMatch(ed) && !findFrom(false))
        return;
    ed = main->currentEditor();
    if (!ed)
        return;
    const long matchStart = ed->SendScintilla(
        QsciScintillaBase::SCI_GETSELECTIONSTART);
    const long matchEnd = ed->SendScintilla(
        QsciScintillaBase::SCI_GETSELECTIONEND);
    if (checkSelection->isChecked() && selectionEditor != ed) {
        selectionEditor = ed;
        selectionStart = matchStart;
        selectionEnd = matchEnd;
    }
    QString replacementText = editReplace->text();
    if (checkRegex->isChecked()) {
        // Match against full document text so lookarounds, ^/$, and \b see real context.
        const QString fullText = ed->text();
        const int startUtf16 = utf16PositionForByte(fullText, matchStart);
        const int endUtf16 = utf16PositionForByte(fullText, matchEnd);
        const QRegularExpression regex = buildSearchPattern(
            editFind->text(), checkCase->isChecked(), true, checkWord->isChecked());
        const QRegularExpressionMatch match = regex.match(
            fullText, startUtf16, QRegularExpression::NormalMatch,
            QRegularExpression::AnchorAtOffsetMatchOption);
        if (!match.isValid()) {
            main->reportRegexResult(RegexRunResult::LimitReached, regex);
            return;
        }
        if (!match.hasMatch() || match.capturedStart() != startUtf16
            || match.capturedEnd() != endUtf16) {
            main->statusBar()->showMessage(
                I18n::t(QStringLiteral("Ersetzen fehlgeschlagen.")), 5000);
            return;
        }
        replacementText = expandRegexReplacement(match, replacementText);
    }
    ed->SendScintilla(QsciScintillaBase::SCI_SETTARGETSTART, matchStart);
    ed->SendScintilla(QsciScintillaBase::SCI_SETTARGETEND, matchEnd);
    const QByteArray replacement = replacementText.toUtf8();
    const unsigned int message = QsciScintillaBase::SCI_REPLACETARGET;
    const long oldLength = ed->SendScintilla(QsciScintillaBase::SCI_GETLENGTH);
    ed->beginUndoAction();
    const long inserted = ed->SendScintilla(
        message, static_cast<uintptr_t>(replacement.size()), replacement.constData());
    ed->endUndoAction();
    if (inserted < 0) {
        main->statusBar()->showMessage(
            I18n::t(QStringLiteral("Ersetzen fehlgeschlagen.")), 5000);
        return;
    }
    const long newLength = ed->SendScintilla(QsciScintillaBase::SCI_GETLENGTH);
    if (selectionEditor == ed)
        selectionEnd += newLength - oldLength;
    const long nextPos = matchStart + inserted;
    if (matchStart == matchEnd)
        lastMatchStart = lastMatchEnd = nextPos;
    else
        lastMatchStart = lastMatchEnd = -1;
    ed->SendScintilla(QsciScintillaBase::SCI_SETSELECTIONSTART, nextPos);
    ed->SendScintilla(QsciScintillaBase::SCI_SETSELECTIONEND, nextPos);
    ed->SendScintilla(QsciScintillaBase::SCI_SETCURRENTPOS, nextPos);
    refreshLiveResults();
}

void FindReplaceDialog::replaceAllRegex(long rangeStart, long rangeEnd)
{
    Editor *ed = main->currentEditor();
    if (!ed || ed->isReadOnly())
        return;
    const QString text = ed->text();
    const int rangeStartUtf16 = utf16PositionForByte(text, rangeStart);
    const int rangeEndUtf16 = utf16PositionForByte(text, rangeEnd);
    const QString subject = text.mid(rangeStartUtf16,
                                     rangeEndUtf16 - rangeStartUtf16);
    const QRegularExpression regex = buildSearchPattern(
        editFind->text(), checkCase->isChecked(), true, checkWord->isChecked());
    struct PendingReplacement {
        long start;
        long end;
        QString text;
    };
    QVector<PendingReplacement> pending;
    Utf16ByteMapper mapper(subject, rangeStart);
    const RegexRunResult searchResult = forEachRegexMatch(
        regex, subject, [&](const QRegularExpressionMatch &match) {
            const auto positions = mapper.mapMatch(
                match.capturedStart(), match.capturedLength());
            pending.append({positions.first, positions.second,
                            expandRegexReplacement(match, editReplace->text())});
        }, 0, RegexTimeBudgetMs, 100000);
    const bool resultLimitReached = searchResult == RegexRunResult::LimitReached
                                    && pending.size() >= 100000;
    if (searchResult != RegexRunResult::Completed && !resultLimitReached) {
        main->reportRegexResult(searchResult, regex);
        return;
    }
    if (pending.isEmpty()) {
        main->statusBar()->showMessage(
            I18n::t(QStringLiteral("Keine Treffer.")), 6000);
        return;
    }

    int count = 0;
    bool failed = false;
    bool replaceTimeLimit = false;
    QElapsedTimer replaceClock;
    replaceClock.start();
    ed->beginUndoAction();
    for (int i = pending.size() - 1; i >= 0; --i) {
        if (replaceClock.elapsed() > RegexTimeBudgetMs) {
            replaceTimeLimit = true;
            break;
        }
        const PendingReplacement &item = pending.at(i);
        ed->SendScintilla(QsciScintillaBase::SCI_SETTARGETSTART, item.start);
        ed->SendScintilla(QsciScintillaBase::SCI_SETTARGETEND, item.end);
        const QByteArray replacement = item.text.toUtf8();
        const long inserted = ed->SendScintilla(
            QsciScintillaBase::SCI_REPLACETARGET,
            static_cast<uintptr_t>(replacement.size()), replacement.constData());
        if (inserted < 0) {
            failed = true;
            break;
        }
        ++count;
    }
    ed->endUndoAction();
    refreshLiveResults();
    if (failed) {
        main->statusBar()->showMessage(
            I18n::t(QStringLiteral("Ersetzen fehlgeschlagen.")), 5000);
        return;
    }
    if (replaceTimeLimit) {
        main->statusBar()->showMessage(
            I18n::t("Ersetzen nach 250 ms gestoppt; %1 Ersetzungen wurden ausgeführt.")
                .arg(count), 6000);
        return;
    }
    QString message = count
        ? I18n::t(QStringLiteral("%1 Treffer ersetzt.")).arg(count)
        : I18n::t(QStringLiteral("Keine Treffer."));
    if (resultLimitReached)
        message += I18n::t(QStringLiteral(" Limit von 100000 Ersetzungen erreicht."));
    main->statusBar()->showMessage(message, 6000);
}

void FindReplaceDialog::replaceAll()
{
    Editor *ed = main->currentEditor();
    if (!ed || ed->isReadOnly())
        return;
    const QString pattern = editFind->text();
    if (pattern.isEmpty())
        return;
    if (checkSelection->isChecked() && !ed->hasSelectedText()) {
        main->statusBar()->showMessage(
            I18n::t(QStringLiteral("Bitte zuerst einen Textbereich auswählen.")), 5000);
        return;
    }

    const bool inSelection = checkSelection->isChecked();
    long rangeStart = inSelection
        ? ed->SendScintilla(QsciScintillaBase::SCI_GETSELECTIONSTART) : 0;
    long rangeEnd = inSelection
        ? ed->SendScintilla(QsciScintillaBase::SCI_GETSELECTIONEND)
        : ed->SendScintilla(QsciScintillaBase::SCI_GETLENGTH);
    if (checkRegex->isChecked()) {
        replaceAllRegex(rangeStart, rangeEnd);
        return;
    }
    const long oldFlags = ed->SendScintilla(
        QsciScintillaBase::SCI_GETSEARCHFLAGS);
    long flags = checkCase->isChecked() ? QsciScintillaBase::SCFIND_MATCHCASE : 0;
    if (checkWord->isChecked())
        flags |= QsciScintillaBase::SCFIND_WHOLEWORD;
    ed->SendScintilla(QsciScintillaBase::SCI_SETSEARCHFLAGS, flags);

    const QByteArray needle = pattern.toUtf8();
    const QByteArray replacement = editReplace->text().toUtf8();
    const unsigned int replaceMessage = QsciScintillaBase::SCI_REPLACETARGET;
    long next = rangeStart;
    int count = 0;
    ed->beginUndoAction();
    while (next >= rangeStart && next <= rangeEnd && count < 100000) {
        ed->SendScintilla(QsciScintillaBase::SCI_SETTARGETSTART, next);
        ed->SendScintilla(QsciScintillaBase::SCI_SETTARGETEND, rangeEnd);
        const long found = ed->SendScintilla(
            QsciScintillaBase::SCI_SEARCHINTARGET,
            static_cast<uintptr_t>(needle.size()), needle.constData());
        if (found < 0)
            break;
        const long matchStart = ed->SendScintilla(
            QsciScintillaBase::SCI_GETTARGETSTART);
        const long matchEnd = ed->SendScintilla(
            QsciScintillaBase::SCI_GETTARGETEND);
        const bool emptyMatch = matchStart == matchEnd;
        const bool emptyAtRangeEnd = emptyMatch && matchEnd == rangeEnd;
        const long oldLength = ed->SendScintilla(
            QsciScintillaBase::SCI_GETLENGTH);
        const long inserted = ed->SendScintilla(
            replaceMessage, static_cast<uintptr_t>(replacement.size()),
            replacement.constData());
        const long newLength = ed->SendScintilla(
            QsciScintillaBase::SCI_GETLENGTH);
        rangeEnd += newLength - oldLength;
        ++count;
        if (emptyAtRangeEnd)
            break;
        next = matchStart + qMax(0L, inserted);
        if (emptyMatch) {
            if (next >= rangeEnd)
                break;
            const long previous = next;
            next = ed->SendScintilla(
                QsciScintillaBase::SCI_POSITIONRELATIVE, next, 1L);
            if (next <= previous)
                break;
        }
    }
    ed->endUndoAction();
    ed->SendScintilla(QsciScintillaBase::SCI_SETSEARCHFLAGS, oldFlags);
    refreshLiveResults();
    QString message = count
        ? I18n::t(QStringLiteral("%1 Treffer ersetzt.")).arg(count)
        : I18n::t(QStringLiteral("Keine Treffer."));
    if (count >= 100000)
        message += I18n::t(QStringLiteral(" Limit von 100000 Ersetzungen erreicht."));
    main->statusBar()->showMessage(message, 6000);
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
    if (argc == 2 && qstrcmp(argv[1], "--version") == 0) {
        QTextStream(stdout) << "NppLX " << NPPLX_VERSION << "\n";
        return 0;
    }
    if (argc == 2 && qstrcmp(argv[1], "--help") == 0) {
        QTextStream(stdout)
            << "NppLX " << NPPLX_VERSION << "\n"
            << "Verwendung: npplx [Dateien ...]\n"
            << "            npplx --to-pdf <Eingabedatei> [Ausgabe.pdf] [--plain]\n"
            << "            npplx --version | --help\n";
        return 0;
    }
    const bool convertMode = hasToPdfFlag(argc, argv);
    for (int i = 1; i < argc; ++i) {
        if (qstrncmp(argv[i], "--", 2) != 0)
            continue;
        if (qstrcmp(argv[i], "--to-pdf") == 0
            || (convertMode && qstrcmp(argv[i], "--plain") == 0))
            continue;
        QTextStream(stderr) << "Unbekannte Option: " << argv[i] << "\n";
        return 2;
    }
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
            else if (a.startsWith(QLatin1String("--"))) {
                QTextStream(stderr) << "Unbekannte Option: " << a << "\n";
                return 2;
            } else if (inPath.isEmpty())
                inPath = a;
            else if (outPath.isEmpty())
                outPath = a;
            else {
                QTextStream(stderr) << "Zu viele Dateiangaben.\n";
                return 2;
            }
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
        if (QFileInfo(outPath).isSymLink()) {
            QTextStream(stderr) << I18n::t("PDF-Ziel darf kein symbolischer Link sein.")
                                << "\n";
            return 2;
        }
        if (pathsReferToSameFile(inPath, outPath)) {
            QTextStream(stderr) << I18n::t("Eingabe und Ausgabe dürfen nicht identisch sein.")
                                << "\n";
            return 2;
        }
        return convertToPdfCli(inPath, outPath, plain);
    }

    {
        const QStringList iconPaths = {
            QStringLiteral("/usr/share/icons/hicolor/scalable/apps/npplx.svg"),
            QCoreApplication::applicationDirPath() + QStringLiteral("/../assets/npplx.svg"),
            QCoreApplication::applicationDirPath() + QStringLiteral("/../share/icons/hicolor/scalable/apps/npplx.svg"),
            QStringLiteral("assets/npplx.svg"),
        };
        for (const QString &ip : iconPaths) {
            if (QFileInfo::exists(ip)) {
                QApplication::setWindowIcon(QIcon(ip));
                break;
            }
        }
    }
    MainWindow window;
    window.show();
    return QApplication::exec();
}
