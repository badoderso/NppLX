// Offscreen UI, accessibility, theme and rendering performance tests.
#include <QAbstractButton>
#include <QImage>
#include <QScrollBar>

#define main npplx_app_main
#define protected public
#include "../main.cpp"
#undef main
#undef protected

#include <QElapsedTimer>
#include <QEventLoop>
#include <QTimer>

static int failures = 0;
static int checks = 0;

#define CHECK(cond, msg) do { \
    ++checks; \
    if (!(cond)) { ++failures; \
        printf("FAIL [%s:%d]: %s\n", __FILE__, __LINE__, msg); } \
    else { printf("ok   %s\n", msg); } \
} while (0)

static double wcagLuminance(const QColor &color)
{
    const auto linear = [](int component) {
        const double value = static_cast<double>(component) / 255.0;
        return value <= 0.04045
            ? value / 12.92
            : std::pow((value + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * linear(color.red())
         + 0.7152 * linear(color.green())
         + 0.0722 * linear(color.blue());
}

static double wcagRatio(const QColor &first, const QColor &second)
{
    const double a = wcagLuminance(first);
    const double b = wcagLuminance(second);
    return (std::max(a, b) + 0.05) / (std::min(a, b) + 0.05);
}

static QColor blendedColor(const QColor &foreground, const QColor &background, int alpha)
{
    const auto channel = [alpha](int front, int back) {
        return (front * alpha + back * (255 - alpha) + 127) / 255;
    };
    return QColor(channel(foreground.red(), background.red()),
                  channel(foreground.green(), background.green()),
                  channel(foreground.blue(), background.blue()));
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

static int contrastingPixels(const QImage &image, const QColor &background)
{
    if (image.isNull())
        return 0;
    int count = 0;
    for (int y = 0; y < image.height(); y += 2) {
        for (int x = 0; x < image.width(); x += 2) {
            const QColor pixel = QColor::fromRgb(image.pixel(x, y));
            const int distance = std::abs(pixel.red() - background.red())
                + std::abs(pixel.green() - background.green())
                + std::abs(pixel.blue() - background.blue());
            if (distance > 96)
                ++count;
        }
    }
    return count;
}

static void drainDeferredDelete()
{
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCoreApplication::processEvents();
}

static void checkTarget(QWidget *widget, const std::string &label)
{
    const bool pass = widget && widget->width() >= 44 && widget->height() >= 44;
    if (!pass && widget) {
        printf("info target %s: %s %dx%d\n", label.c_str(),
               widget->metaObject()->className(), widget->width(), widget->height());
    }
    CHECK(pass, label.c_str());
}

static void checkDialogTargets(QDialog *dialog, const QString &name)
{
    const std::string prefix = name.toStdString();
    for (QAbstractButton *button : dialog->findChildren<QAbstractButton *>())
        if (button->isVisible())
            checkTarget(button, prefix + " button target");
    for (QLineEdit *edit : dialog->findChildren<QLineEdit *>())
        if (edit->isVisible())
            checkTarget(edit, prefix + " line-edit target");
    for (QAbstractSpinBox *spin : dialog->findChildren<QAbstractSpinBox *>())
        if (spin->isVisible())
            checkTarget(spin, prefix + " spin-box target");
    for (QComboBox *combo : dialog->findChildren<QComboBox *>())
        if (combo->isVisible())
            checkTarget(combo, prefix + " combo-box target");
    CHECK(dialog->layout()
              && dialog->layout()->contentsMargins() == QMargins(16, 16, 16, 16),
          (prefix + " uses 16px outer margins").c_str());
}

static void testContrastAndTokens()
{
    printf("== UI: unabhängige Kontrast- und Token-Prüfung ==\n");
    const std::vector<std::string> roles = {
        "comment", "string", "number", "keyword", "type", "operator",
        "tag", "preproc", "decorator", "error", "label", "regex", "default"
    };
    for (const Theme &theme : themes()) {
        const std::string prefix = std::string("theme ") + theme.key;
        CHECK(wcagRatio(theme.fg, theme.bg) >= 4.5,
              (prefix + " text contrast").c_str());
        CHECK(wcagRatio(theme.selFg, theme.selBg) >= 4.5,
              (prefix + " selection contrast").c_str());
        CHECK(wcagRatio(theme.foldFg, theme.bg) >= 4.5,
              (prefix + " line-number contrast").c_str());
        CHECK(wcagRatio(theme.edge, theme.bg) >= 3.0,
              (prefix + " edge contrast").c_str());
        CHECK(wcagRatio(theme.caret, theme.bg) >= 3.0,
              (prefix + " caret contrast").c_str());
        for (const std::string &role : roles) {
            const QColor color = roleColor(role, theme.dark);
            CHECK(wcagRatio(color, theme.bg) >= 4.5,
                  (prefix + " syntax " + role).c_str());
        }
        const QString preview = mdPreviewCss(theme);
        CHECK(!preview.contains(QRegularExpression(QStringLiteral("%[1-8]"))),
              (prefix + " preview placeholders resolved").c_str());
        const QString qss = appStyleSheet(theme);
        CHECK(!qss.contains(QRegularExpression(QStringLiteral("@[a-z]+@"))),
              (prefix + " stylesheet tokens resolved").c_str());
    }

    for (const Theme &theme : themes()) {
        const QString key = QLatin1String(theme.key);
        const Chrome c = chromeFor(theme);
        const std::string prefix = key.toStdString() + " chrome";
        CHECK(c.panel == theme.bg, (prefix + " panel matches document").c_str());
        CHECK(wcagRatio(theme.selBg, theme.bg) >= 3.0,
              (prefix + " selection/background").c_str());
        const QColor indicator = c.accentText;
        CHECK(wcagRatio(blendedColor(indicator, theme.bg, 220), theme.bg) >= 3.0,
              (prefix + " search indicator/background").c_str());
        CHECK(wcagRatio(c.text, c.panel) >= 4.5, (prefix + " text/panel").c_str());
        CHECK(wcagRatio(c.text, c.window) >= 4.5, (prefix + " text/window").c_str());
        CHECK(wcagRatio(c.secondary, c.panel) >= 4.5,
              (prefix + " secondary/panel").c_str());
        CHECK(wcagRatio(c.secondary, c.window) >= 4.5,
              (prefix + " secondary/window").c_str());
        CHECK(wcagRatio(c.controlBorder, c.panel) >= 3.0,
              (prefix + " control/panel").c_str());
        CHECK(wcagRatio(c.controlBorder, c.window) >= 3.0,
              (prefix + " control/window").c_str());
        CHECK(wcagRatio(c.accent, c.panel) >= 3.0, (prefix + " focus/panel").c_str());
        CHECK(wcagRatio(c.accent, c.window) >= 3.0, (prefix + " focus/window").c_str());
        CHECK(wcagRatio(c.accentText, c.panel) >= 4.5,
              (prefix + " link/panel").c_str());
        CHECK(wcagRatio(c.selectedText, c.selected) >= 4.5,
              (prefix + " selected text").c_str());
        CHECK(wcagRatio(c.primaryText, c.primary) >= 4.5,
              (prefix + " primary text").c_str());
        CHECK(wcagRatio(c.secondary, c.hover) >= 3.0,
              (prefix + " close icon hover").c_str());
    }

    const QString qss = appStyleSheet(themeByKey(QStringLiteral("dark")));
    CHECK(qss.contains(QStringLiteral("QMainWindow::separator")),
          "Dock-Separator ist thematisch und mit Hover gestylt");
    CHECK(qss.contains(QStringLiteral("width: 2px; height: 2px;"))
              && qss.contains(QStringLiteral("padding: 21px;"))
              && qss.contains(QStringLiteral("background-clip: content")),
          "Dock-Separator kombiniert 44px-Griffflaeche mit 2px-Linie");
    CHECK(qss.contains(QStringLiteral("QCheckBox::indicator:focus"))
              && qss.contains(QStringLiteral("QRadioButton::indicator:focus")),
          "Checkbox- und Radiofokus sind sichtbar");
    CHECK(qss.contains(QStringLiteral("QScrollBar:vertical { background: transparent; width: 44px;"))
              && qss.contains(QStringLiteral("QScrollBar::handle:vertical { background: %1")
                  .arg(chromeFor(themeByKey(QStringLiteral("dark"))).controlBorder.name())),
          "Scrollbars kombinieren 44px-Ziele mit kontrastreichem Griff");
    CHECK(!qss.contains(QStringLiteral("border-radius: 6px"))
              && !qss.contains(QStringLiteral("border-radius: 10px")),
          "Radien folgen der Token-Skala R4/R8/R12/R16");
    CHECK(qss.contains(QStringLiteral("QDockWidget {"))
              && qss.contains(QStringLiteral("border-radius: 16px; padding: 8px;"))
              && qss.contains(QStringLiteral("border-radius: 0 0 16px 16px; padding: 8px;")),
          "Dock- und Tab-Pane-Radien sind konzentrisch zu ihrem Padding");
}

static void testMainWindow(const QString &shotDir)
{
    printf("== UI: Hauptfenster, Vorschau, Themes und Tabs ==\n");
    QTemporaryDir documents;
    CHECK(documents.isValid(), "UI-Testdokumente erstellt");
    const QString markdownPath = documents.path() + QStringLiteral("/sample.md");
    const QByteArray markdown =
        "# NppLX Arbeitsbereich\n\n"
        "Ein ruhiger Editor für Code, Notizen und Dokumente.\n\n"
        "## Projektübersicht\n\n"
        "- **Lokal arbeiten:** Dateien bleiben auf diesem Rechner.\n"
        "- *Fokussiert schreiben:* klare Typografie und ausreichend Weißraum.\n"
        "- `Ctrl+K` öffnet die Befehlspalette.\n\n"
        "> Die Vorschau zeigt Inhalte direkt neben dem Dokument.\n\n"
        "```cpp\nint main() {\n    return 0;\n}\n```\n\n"
        "| Funktion | Tastenkürzel |\n| --- | --- |\n"
        "| Suchen | Ctrl+F |\n| Handbuch | F1 |\n\n"
        "[Projektwebsite](https://example.com)\n";
    CHECK(writeBytes(markdownPath, markdown), "Markdown-Testdatei geschrieben");

    MainWindow window;
    window.resize(1280, 800);
    window.openFile(markdownPath);
    QCoreApplication::processEvents();
    CHECK(window.mdView->toPlainText().contains(QStringLiteral("Arbeitsbereich")),
          "Markdown rendert bereits vor dem ersten show");
    CHECK(!window.dockMd->isHidden(), "Markdown-Dock ist vor show explizit sichtbar");
    window.show();
    QCoreApplication::processEvents();
    CHECK(window.dockMd->isVisible() && window.mdView->isVisible(),
          "Markdown-Dock und Viewport sind nach show sichtbar");
    window.hide();
    QCoreApplication::processEvents();
    CHECK(!window.mdDockUserClosed,
          "Verstecken des Hauptfensters gilt nicht als manuelles Dock-Schliessen");
    window.show();
    QCoreApplication::processEvents();
    CHECK(window.dockMd->isVisible() && !window.mdDockUserClosed,
          "Markdown-Dock wird nach dem Fensterwechsel korrekt wieder sichtbar");
    CHECK(window.mdView->document()->documentMargin() == 24,
          "Markdown-Dokument nutzt 24px Innenabstand");
    CHECK(window.dockMd->width() >= 400 && window.dockMd->width() <= 520
              && window.mdView->width() >= 340,
          "Markdown-Dock verhindert gequetschte Vorschau und h1-Umbrueche");
    const int mdSeparatorWidth = window.dockMd->geometry().left()
        - (window.centralWidget()->geometry().right() + 1);
    CHECK(mdSeparatorWidth >= 44,
          "Tatsaechliche Dock-Trennlinie besitzt eine 44px-Griffflaeche");
    CHECK(window.dockMd->titleBarWidget()
              && window.dockMd->titleBarWidget()->objectName() == QLatin1String("dockTitleBar")
              && window.dockResults->titleBarWidget()
              && window.dockOut->titleBarWidget()
              && window.findChildren<QWidget *>(QStringLiteral("dockTitleBar")).size() == 3
              && window.findChildren<QWidget *>(QStringLiteral("dockHeader")).isEmpty()
              && window.mdView->parentWidget()->layout()->count() == 1,
          "Jedes Dock besitzt genau eine moderne Kopfzeile");
    int dockTitleButtons = 0;
    bool dockTitleTargets = true;
    for (QToolButton *button : window.findChildren<QToolButton *>(QStringLiteral("dockTitleButton"))) {
        ++dockTitleButtons;
        dockTitleTargets = dockTitleTargets && button->minimumWidth() >= 44
                           && button->minimumHeight() >= 44;
        if (button->isVisible())
            checkTarget(button, "Dock-Titel Button-Ziel");
    }
    CHECK(dockTitleButtons == 6 && dockTitleTargets,
          "Alle sechs Dock-Float/CloseButtons besitzen 44px-Ziele");
    int visibleScrollbars = 0;
    bool scrollbarTargets = true;
    for (QScrollBar *bar : window.mdView->findChildren<QScrollBar *>()) {
        if (!bar->isVisible())
            continue;
        ++visibleScrollbars;
        scrollbarTargets = scrollbarTargets
            && (bar->orientation() == Qt::Vertical ? bar->width() >= 44
                                                   : bar->height() >= 44);
    }
    CHECK(visibleScrollbars > 0 && scrollbarTargets,
          "Sichtbare Scrollbars besitzen 44px-Interaktionsflaeche");
    CHECK(window.minimumWidth() >= 800 && window.minimumHeight() >= 600,
          "Hauptfenster erzwingt eine nutzbare Mindestgroesse");
    CHECK(window.statusBar()->height() >= 36,
          "Statusleiste ist ausreichend hoch und lesbar");

    const QFont uiFont = QApplication::font();
    CHECK((uiFont.pointSizeF() >= 11.0) || (uiFont.pixelSize() >= 15),
          "UI-Schrift erreicht 15px bei 96dpi");
    CHECK(MinFontSize >= 9, "Editor-Zoom unterschreitet keine Lesbarkeitsgrenze");
    CHECK(!QApplication::isEffectEnabled(Qt::UI_AnimateMenu)
              && !QApplication::isEffectEnabled(Qt::UI_FadeMenu)
              && !QApplication::isEffectEnabled(Qt::UI_AnimateCombo)
              && !QApplication::isEffectEnabled(Qt::UI_AnimateTooltip)
              && !QApplication::isEffectEnabled(Qt::UI_FadeTooltip),
          "Nicht essenzielle UI-Animationen sind deaktiviert");

    CHECK(window.menuBar()->height() >= 44, "Menueleiste ist mindestens 44px hoch");
    for (QAction *action : window.menuBar()->actions()) {
        const QRect geometry = window.menuBar()->actionGeometry(action);
        if (geometry.width() < 44 || geometry.height() < 44) {
            const QByteArray text = action->text().toUtf8();
            printf("info menu action %s: %dx%d, menu height %d\n",
                   text.constData(), geometry.width(), geometry.height(),
                   window.menuBar()->height());
        }
        CHECK(geometry.width() >= 44 && geometry.height() >= 44,
              "Menueaktion besitzt 44px-Ziel");
    }
    QToolBar *toolbar = window.mainToolBar;
    printf("info: Toolbar-Hoehe %d px\n", toolbar ? toolbar->height() : 0);
    CHECK(toolbar && toolbar->height() >= 80 && toolbar->height() <= 96,
          "Haupt-Toolbar ist großzügig und nicht überdimensioniert");
    CHECK(toolbar && toolbar->iconSize().width() >= 30
              && toolbar->iconSize().height() >= 30,
          "Toolbar verwendet große 30px-Icons");
    CHECK(window.runToolbarSeparator && !window.runToolbarSeparator->isVisible(),
          "Nicht ausfuehrbare Sprache lässt keinen verwaisten Run-Separator");
    CHECK(window.toolbarIconActions.size() == 8,
          "Alle acht Toolbar-Aktionen besitzen themefähige Ikonen");
    int visibleToolActions = 0;
    bool toolActionTargets = true;
    bool toolActionTooltips = true;
    if (toolbar) {
        for (QAction *action : toolbar->actions()) {
            if (action->isSeparator())
                continue;
            QWidget *widget = toolbar->widgetForAction(action);
            if (!widget || !widget->isVisible())
                continue;
            ++visibleToolActions;
            toolActionTargets = toolActionTargets
                && widget->width() >= 44 && widget->height() >= 44;
            const QString key = action->shortcut().toString(QKeySequence::PortableText);
            toolActionTooltips = toolActionTooltips
                && (key.isEmpty() || action->toolTip().contains(key));
        }
    }
    CHECK(visibleToolActions >= 6 && toolActionTargets,
          "Alle sichtbaren Toolbar-Aktionen besitzen mindestens 44x44px");
    CHECK(toolActionTooltips, "Toolbar-Tooltips erklären die zugehörigen Shortcuts");
    QMenu *wineMenu = nullptr;
    QMenu *languageMenu = nullptr;
    QMenu *fileMenu = nullptr;
    for (QAction *action : window.menuBar()->actions()) {
        if (action->text() == QLatin1String("Notepad++ (Wine)"))
            wineMenu = action->menu();
        if (action->text() == I18n::t(QStringLiteral("Sprache")))
            languageMenu = action->menu();
        if (action->text() == I18n::t(QStringLiteral("Datei")))
            fileMenu = action->menu();
    }
    CHECK(languageMenu && languageMenu->actions().size() <= 3,
          "Sprachauswahl ist ein suchbarer Dialog statt 82 flacher Menueeintraege");
    CHECK(fileMenu && fileMenu->actions().count(window.actReadOnly) == 1,
          "Dateimenue enthaelt keine doppelten Action-Eintraege");
    CHECK(wineMenu && wineMenu->actions().size() == 6,
          "Wine-Menü bietet Setup, Start, NppAmbience, DLL-Installation und Plugin-Ordner");
    const QList<QAction *> wineActions = wineMenu
        ? wineMenu->actions() : QList<QAction *>();
    const int ambienceActions = static_cast<int>(std::count_if(
        wineActions.begin(), wineActions.end(), [](QAction *action) {
            return action->text().contains(QStringLiteral("NppAmbience"));
        }));
    CHECK(ambienceActions == 2,
          "NppAmbience von Konsales besitzt eigene Setup- und Startaktionen");
    if (wineMenu && !wineMenu->actions().isEmpty()) {
        QTemporaryDir noLauncher;
        const QByteArray oldPath = qgetenv("PATH");
        qputenv("PATH", noLauncher.path().toUtf8());
        wineMenu->actions().first()->trigger();
        qputenv("PATH", oldPath);
        CHECK(window.statusBar()->currentMessage().contains(QStringLiteral("Launcher")),
              "Fehlender Wine-Launcher wird verständlich statt still gemeldet");
    }
    window.statusBar()->clearMessage();
    for (QAbstractButton *button : window.findChildren<QAbstractButton *>())
        if (button->isVisible())
            checkTarget(button, "Hauptfenster Button-Ziel");
    for (int index = 0; index < window.tabs->count(); ++index) {
        const QRect tab = window.tabs->tabBar()->tabRect(index);
        CHECK(tab.width() >= 44 && tab.height() >= 44, "Tab besitzt 44px-Ziel");
        QToolButton *close = qobject_cast<QToolButton *>(
            window.tabs->tabBar()->tabButton(index, QTabBar::RightSide));
        checkTarget(close, "Tab-Close besitzt eigenes 44px-Ziel");
    }
    CHECK(!window.tabs->tabsClosable(),
          "Eigene Tab-Buttons ersetzen die zu kleinen Standard-Subcontrols");

    window.setTheme(QStringLiteral("light"));
    QCoreApplication::processEvents();
    const QString lightPath = shotDir + QStringLiteral("/window-light.png");
    CHECK(window.grab().save(lightPath) && QFileInfo(lightPath).size() > 1000,
          "Helles Hauptfenster als PNG erfasst");
    const QImage lightWindowImage(lightPath);
    CHECK(lightWindowImage.pixelColor(5, 5).lightness() > 128,
          "Hell-Screenshot ist pixelbasiert nachweislich hell");
    const QByteArray lightImage = readBytes(lightPath);
    const QImage lightPreview = window.mdView->grab().toImage();
    CHECK(lightPreview.save(shotDir + QStringLiteral("/preview-light.png"))
              && contrastingPixels(lightPreview, themeByKey(QStringLiteral("light")).bg) > 50,
          "Helle Markdown-Aufnahme enthält nachweislich sichtbare Textpixel");
    const QImage lightToolbarIcon = window.toolbarIconActions.isEmpty()
        ? QImage() : window.toolbarIconActions.first()->icon().pixmap(28, 28).toImage();
    window.setTheme(QStringLiteral("dark"));
    QCoreApplication::processEvents();
    const QString darkCss = window.mdView->document()->defaultStyleSheet();
    CHECK(darkCss.contains(QStringLiteral("#1c1c20"))
              && darkCss.contains(QStringLiteral("#f5f5f7")),
          "Theme-Wechsel rendert Markdown-CSS neu");
    CHECK(window.mdView->toPlainText().contains(QStringLiteral("Arbeitsbereich")),
          "Theme-Wechsel erhaelt sichtbares Markdown");
    const QImage darkPreview = window.mdView->grab().toImage();
    CHECK(darkPreview.save(shotDir + QStringLiteral("/preview-dark.png"))
              && contrastingPixels(darkPreview, themeByKey(QStringLiteral("dark")).bg) > 50,
          "Dunkle Markdown-Aufnahme enthält nachweislich sichtbare Textpixel");
    const QImage darkToolbarIcon = window.toolbarIconActions.isEmpty()
        ? QImage() : window.toolbarIconActions.first()->icon().pixmap(28, 28).toImage();
    CHECK(!window.toolbarIconActions.isEmpty()
              && lightToolbarIcon.cacheKey() != darkToolbarIcon.cacheKey(),
          "Toolbar-Ikonen werden beim Theme-Wechsel neu eingefärbt");
    const QString darkPath = shotDir + QStringLiteral("/window-dark.png");
    CHECK(window.grab().save(darkPath) && QFileInfo(darkPath).size() > 1000,
          "Dunkles Hauptfenster als PNG erfasst");
    const QImage darkWindowImage(darkPath);
    CHECK(darkWindowImage.pixelColor(5, 5).lightness() < 128,
          "Dunkel-Screenshot ist pixelbasiert nachweislich dunkel");
    CHECK(lightImage != readBytes(darkPath),
          "Hell- und Dunkel-Screenshots unterscheiden sich");

    QElapsedTimer themeTimer;
    themeTimer.start();
    for (int index = 0; index < 18; ++index) {
        const Theme &theme = themes().at(static_cast<size_t>(index) % themes().size());
        window.setTheme(QLatin1String(theme.key));
        QCoreApplication::processEvents();
    }
    const qint64 themeMs = themeTimer.elapsed();
    printf("info: 18 Theme-Wechsels in %lld ms\n", static_cast<long long>(themeMs));
    CHECK(themeMs < 5000, "18 Theme-Wechsel bleiben unter 5s");
    window.setTheme(QStringLiteral("light"));
    QCoreApplication::processEvents();

    window.newDocument();
    Editor *victim = window.currentEditor();
    victim->setModified(false);
    QPointer<Editor> victimGuard(victim);
    QPointer<Editor> otherGuard(window.editors.first());
    const int oldIndex = window.tabs->indexOf(victim);
    window.tabs->tabBar()->moveTab(oldIndex, 0);
    QCoreApplication::processEvents();
    const int movedIndex = window.tabs->indexOf(victim);
    CHECK(movedIndex == 0, "Tab wurde für Close-Test verschoben");
    QToolButton *close = qobject_cast<QToolButton *>(
        window.tabs->tabBar()->tabButton(movedIndex, QTabBar::RightSide));
    QPointer<QWidget> closeGuard(close);
    CHECK(close != nullptr, "Verschobener Tab besitzt Close-Button");
    if (close)
        close->click();
    drainDeferredDelete();
    CHECK(victimGuard.isNull(), "Close-Button löscht genau das verschobene Dokument");
    CHECK(!otherGuard.isNull() && window.editors.contains(otherGuard.data()),
          "Anderes Dokument bleibt nach verschobenem Close erhalten");
    CHECK(window.tabs->count() == 2, "Tab-Anzahl nach Close ist korrekt");
    CHECK(closeGuard.isNull(), "Entfernter Tab-Button wird freigegeben");

    window.showFindDialog();
    QCoreApplication::processEvents();
    CHECK(window.findDialog && window.findDialog->isVisible(),
          "Suchen/Ersetzen-Dialog ist sichtbar");
    if (window.findDialog) {
        checkDialogTargets(window.findDialog, QStringLiteral("Find"));
        CHECK(window.findDialog->grab().save(shotDir + QStringLiteral("/find.png")),
              "Suchen/Ersetzen-Dialog als PNG erfasst");
        window.findDialog->hide();
    }

    for (Editor *editor : window.editors)
        editor->setModified(false);
    window.mdTimer->stop();
    window.findTimer->stop();
    window.findState.reset();
    window.actRunStop->trigger();
    window.closeAll();
    drainDeferredDelete();
}

static bool checkModalBasics(QDialog *dialog, const QString &name)
{
    CHECK(dialog != nullptr, (name + " ist modal erreichbar").toStdString().c_str());
    if (!dialog)
        return false;
    checkDialogTargets(dialog, name);
    return true;
}

static void startSafetyTimer(QTimer &timer, MainWindow &window)
{
    timer.setSingleShot(true);
    timer.setInterval(5000);
    QObject::connect(&timer, &QTimer::timeout, &window, [] {
        if (QWidget *dialog = QApplication::activeModalWidget())
            dialog->close();
    });
    timer.start();
}

static void testModalDialogs(MainWindow &window, const QString &shotDir)
{
    printf("== UI: modale Dialoge und Zielgroessen ==\n");
    bool manualRan = false;
    QTimer manualSafety;
    QTimer::singleShot(0, &window, [&] {
        manualRan = true;
        QDialog *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        if (!checkModalBasics(dialog, QStringLiteral("Handbuch"))) {
            if (dialog)
                dialog->reject();
            return;
        }
        QTreeWidget *tree = dialog->findChild<QTreeWidget *>();
        int entries = 0;
        if (tree)
            for (int index = 0; index < tree->topLevelItemCount(); ++index)
                entries += tree->topLevelItem(index)->childCount();
        CHECK(tree && entries > 50, "Handbuch enthaelt alle kuratierten und Menue-Eintraege");
        CHECK(dialog->grab().save(shotDir + QStringLiteral("/manual.png")),
              "Handbuch als PNG erfasst");
        dialog->reject();
    });
    startSafetyTimer(manualSafety, window);
    window.showManual();
    manualSafety.stop();
    CHECK(manualRan, "Handbuch-Testcallback ausgefuehrt");

    bool paletteRan = false;
    QTimer paletteSafety;
    QTimer::singleShot(0, &window, [&] {
        paletteRan = true;
        QDialog *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        if (!checkModalBasics(dialog, QStringLiteral("Palette"))) {
            if (dialog)
                dialog->reject();
            return;
        }
        QListWidget *list = dialog->findChild<QListWidget *>();
        CHECK(list && list->count() > 10, "Befehlspalette enthaelt Befehle");
        CHECK(list && list->count() > 0 && list->item(0)->sizeHint().height() >= 44,
              "Palettenzeilen sind mindestens 44px hoch");
        CHECK(dialog->grab().save(shotDir + QStringLiteral("/palette.png")),
              "Befehlspalette als PNG erfasst");
        dialog->reject();
    });
    startSafetyTimer(paletteSafety, window);
    window.showCommandPalette();
    paletteSafety.stop();
    CHECK(paletteRan, "Paletten-Testcallback ausgefuehrt");

    bool languageRan = false;
    QTimer languageSafety;
    QTimer::singleShot(0, &window, [&] {
        languageRan = true;
        QDialog *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        if (!checkModalBasics(dialog, QStringLiteral("Sprachauswahl"))) {
            if (dialog)
                dialog->reject();
            return;
        }
        QListWidget *list = dialog->findChild<QListWidget *>();
        QLineEdit *filter = dialog->findChild<QLineEdit *>();
        CHECK(list && list->count() == 82,
              "Sprachdialog enthaelt alle 82 Pakete in einer durchsuchbaren Liste");
        if (filter) {
            filter->setText(QStringLiteral("Deutsch"));
            filter->setCursorPosition(3);
            QKeyEvent home(QEvent::KeyPress, Qt::Key_Home, Qt::NoModifier);
            QCoreApplication::sendEvent(filter, &home);
            CHECK(filter->cursorPosition() == 0,
                  "Home bleibt im Sprachfilter eine Textcursor-Taste");
            QKeyEvent end(QEvent::KeyPress, Qt::Key_End, Qt::NoModifier);
            QCoreApplication::sendEvent(filter, &end);
            CHECK(filter->cursorPosition() == filter->text().size(),
                  "End bleibt im Sprachfilter eine Textcursor-Taste");
        }
        int visible = 0;
        if (list)
            for (int row = 0; row < list->count(); ++row)
                if (!list->item(row)->isHidden())
                    ++visible;
        CHECK(visible > 0 && visible < 82,
              "Sprachfilter reduziert die Paketliste ohne leere Ergebnisliste");
        CHECK(dialog->grab().save(shotDir + QStringLiteral("/language.png")),
              "Sprachdialog als PNG erfasst");
        dialog->reject();
    });
    startSafetyTimer(languageSafety, window);
    window.showLanguageDialog();
    languageSafety.stop();
    CHECK(languageRan, "Sprachdialog-Testcallback ausgefuehrt");

    bool filesRan = false;
    QTimer filesSafety;
    QTimer::singleShot(0, &window, [&] {
        filesRan = true;
        QDialog *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        if (!checkModalBasics(dialog, QStringLiteral("Dateisuche"))) {
            if (dialog)
                dialog->reject();
            return;
        }
        CHECK(dialog->grab().save(shotDir + QStringLiteral("/find-files.png")),
              "Dateisuche als PNG erfasst");
        dialog->reject();
    });
    startSafetyTimer(filesSafety, window);
    window.findInFiles();
    filesSafety.stop();
    CHECK(filesRan, "Dateisuche-Testcallback ausgefuehrt");

    bool gotoRan = false;
    QTimer gotoSafety;
    QTimer::singleShot(0, &window, [&] {
        gotoRan = true;
        QDialog *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        checkModalBasics(dialog, QStringLiteral("GeheZu"));
        if (dialog)
            dialog->reject();
    });
    startSafetyTimer(gotoSafety, window);
    window.gotoLine();
    gotoSafety.stop();
    CHECK(gotoRan, "Gehe-zu-Zeile-Testcallback ausgefuehrt");
}

static void testMarkdownLimit(MainWindow &window)
{
    printf("== UI: Markdown-Lasttest und Limit ==\n");
    window.newDocument();
    Editor *editor = window.currentEditor();
    editor->setText(QStringLiteral("# Direkte Vorschau\n\nJetzt **sichtbar**."));
    editor->setModified(false);
    window.applyLexer(editor, QStringLiteral("Markdown"));
    CHECK(window.mdView->toPlainText().contains(QStringLiteral("Direkte Vorschau")),
          "Manueller Sprachwechsel rendert die Markdown-Vorschau sofort");
    editor->setText(QString());
    editor->setModified(false);
    window.renderMd();
    CHECK(window.mdView->toPlainText().contains(QStringLiteral("noch leer")),
          "Leeres Markdown-Dokument zeigt einen erklärenden Empty State");
    window.dockMd->setVisible(true);
    QByteArray dense;
    while (dense.size() <= MaxMarkdownRenderBytes + 2)
        dense += "a\n";

    editor->setText(QString::fromLatin1(dense.left(MaxMarkdownRenderBytes)));
    editor->setModified(false);
    QElapsedTimer timer;
    timer.start();
    window.renderMd();
    const qint64 acceptedMs = timer.elapsed();
    printf("info: dichte Markdown-Vorschau `%lld` Bytes in %lld ms\n",
           static_cast<long long>(MaxMarkdownRenderBytes),
           static_cast<long long>(acceptedMs));
    CHECK(acceptedMs < 1000, "Dichte Markdown-Grenzdatei rendert unter 1s");
    CHECK(window.mdView->toPlainText().size() >= MaxMarkdownRenderBytes - 1,
          "Markdown an der Grenze wird vollstaendig dargestellt");

    editor->setText(QString::fromLatin1(dense.left(MaxMarkdownRenderBytes + 2)));
    editor->setModified(false);
    timer.restart();
    window.renderMd();
    const qint64 skippedMs = timer.elapsed();
    printf("info: uebergrosse Markdown-Vorschau in %lld ms uebersprungen\n",
           static_cast<long long>(skippedMs));
    CHECK(skippedMs < 250, "Uebergrosse Markdown-Datei wird ohne Lagg uebersprungen");
    CHECK(window.mdView->toPlainText().contains(QStringLiteral("16 KiB")),
          "Markdown-Limit wird verstaendlich gemeldet");
    editor->setModified(false);
    window.mdTimer->stop();
}

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("NppLX-ui-test"));
    QApplication::setOrganizationName(QStringLiteral("NppLX-ui-test"));
    QApplication::setStyle(QStringLiteral("Fusion"));
    QTemporaryDir settingsDir;
    QTemporaryDir shotDir;
    if (!settingsDir.isValid() || !shotDir.isValid())
        return 2;
    QString shots = shotDir.path();
    const QString shotOverride = QString::fromUtf8(qgetenv("NPPLX_UI_SHOT_DIR"));
    if (!shotOverride.isEmpty()) {
        shots = shotOverride;
        if (!QDir().mkpath(shots))
            return 2;
    }
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir.path());
    QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, settingsDir.path());
    const QSettings iniProbe(QSettings::IniFormat, QSettings::UserScope,
                             QStringLiteral("NppLX"), QStringLiteral("NppLX"));
    const QSettings nativeProbe(QSettings::NativeFormat, QSettings::UserScope,
                                QStringLiteral("NppLX"), QStringLiteral("NppLX"));
    CHECK(iniProbe.fileName().startsWith(settingsDir.path() + QLatin1Char('/')),
          "IniFormat-QSettings bleiben nachweislich im temporären Verzeichnis");
    CHECK(nativeProbe.fileName().startsWith(settingsDir.path() + QLatin1Char('/')),
          "NativeFormat-QSettings bleiben nachweislich im temporären Verzeichnis");
    const QString root = QDir::cleanPath(QFileInfo(QString::fromUtf8(__FILE__)).absolutePath()
                                         + QStringLiteral("/.."));
    qputenv("NPPLX_I18N_PATH", QFile::encodeName(root + QStringLiteral("/i18n")));

    testContrastAndTokens();
    testMainWindow(shots);

    MainWindow modalWindow;
    modalWindow.show();
    QCoreApplication::processEvents();
    testModalDialogs(modalWindow, shots);
    testMarkdownLimit(modalWindow);
    for (Editor *editor : modalWindow.editors)
        editor->setModified(false);
    modalWindow.findTimer->stop();
    modalWindow.findState.reset();
    modalWindow.actRunStop->trigger();
    modalWindow.closeAll();
    drainDeferredDelete();

    printf("\n==== UI-DESIGN: %d Checks, %d Fehler ====\n", checks, failures);
    return failures ? 1 : 0;
}
