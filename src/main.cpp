#include <QApplication>
#include <QPoint>
#include <QScreen>
#include <QCursor>
#include <QWindow>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQmlContext>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QTimer>
#include <QThread>
#include <QLocalServer>
#include <QLocalSocket>
#include <QQuickWindow>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QSurfaceFormat>
#include <QFileInfo>
#include <QProcess>

#include "Controls.h"
#include "GlassPlate.h"
#include "GlobalShortcuts.h"
#include "LayerShellQt.h"
#include "Log.h"
#include "SessionManager.h"
#include "Settings.h"
#include "TerminalView.h"
#include "VTermBridge.h"

static bool envLoggingEnabled()
{
    const QByteArray value = qgetenv("ARCTOS_LOG").trimmed().toLower();
    return value == "1" || value == "true" || value == "yes" || value == "on";
}

static bool argLoggingEnabled(int argc, char *argv[])
{
    for (int i = 1; i < argc; ++i) {
        const QString arg = QString::fromLocal8Bit(argv[i]);
        if (arg == QLatin1String("--log") || arg == QLatin1String("--verbose")
            || arg == QLatin1String("-v"))
            return true;
    }
    return false;
}

static bool useOverlayMode()
{
    if (QGuiApplication::platformName() != QLatin1String("wayland"))
        return false;
    const QString desktop = qEnvironmentVariable("XDG_CURRENT_DESKTOP");
    const bool layerShellDesktop = desktop.contains(QLatin1String("Hyprland"), Qt::CaseInsensitive)
        || desktop.contains(QLatin1String("sway"), Qt::CaseInsensitive)
        || desktop.contains(QLatin1String("niri"), Qt::CaseInsensitive)
        || desktop.contains(QLatin1String("river"), Qt::CaseInsensitive);
    return !layerShellDesktop;
}

static void installDesktopFile(const char *argv0)
{
    const QString appId = QStringLiteral("io.arctosweblabs.ArctosConsole");
    const QString dir = QDir::homePath() + QStringLiteral("/.local/share/applications");
    QDir().mkpath(dir);
    QFile file(dir + QLatin1Char('/') + appId + QStringLiteral(".desktop"));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
        return;
    QTextStream out(&file);
    const QString exec = QFileInfo(QString::fromLocal8Bit(argv0)).absoluteFilePath();
    out << "[Desktop Entry]\n"
        << "Type=Application\n"
        << "Name=ArctosConsole\n"
        << "Comment=Drop-down terminal\n"
        << "Exec=" << exec << "\n"
        << "Icon=utilities-terminal\n"
        << "Terminal=false\n"
        << "Categories=System;TerminalEmulator;\n"
        << "StartupWMClass=arctosconsole\n";
    file.close();
    QProcess::execute(QStringLiteral("update-desktop-database"), {dir});
}

int main(int argc, char *argv[])
{
    installDesktopFile(argv[0]);

    QSurfaceFormat format = QSurfaceFormat::defaultFormat();
    format.setAlphaBufferSize(8);
    QSurfaceFormat::setDefaultFormat(format);
    QQuickWindow::setDefaultAlphaBuffer(true);

    QApplication app(argc, argv);
    Log::install();
    const bool forceLogging = envLoggingEnabled() || argLoggingEnabled(argc, argv);
    if (forceLogging)
        Log::setEnabled(true);
    app.setApplicationName(QStringLiteral("arctosconsole"));
    app.setDesktopFileName(QStringLiteral("io.arctosweblabs.ArctosConsole"));
    // The drawer hides instead of closing; quitting with the last visible
    // window would kill the tray daemon after the first hide.
    app.setQuitOnLastWindowClosed(false);

    const bool toggleRequested = argc > 1
        && QString::fromLocal8Bit(argv[1]) == QLatin1String("toggle");

    // Toggle mode: talk to a running instance and exit.
    if (toggleRequested) {
        QLocalSocket sock;
        sock.connectToServer(QStringLiteral("arctosconsole"));
        if (sock.waitForConnected(300)) {
            sock.write("toggle\n");
            sock.flush();
            return 0;
        }
        // Not running yet: fall through and start normally.
    }

    Settings::loadBundledFonts();

    qmlRegisterType<VTermBridge>("ArctosConsole", 1, 0, "VTermBridge");
    qmlRegisterType<TerminalView>("ArctosConsole", 1, 0, "TerminalView");
    qmlRegisterType<SessionManager>("ArctosConsole", 1, 0, "SessionManager");
    qmlRegisterType<GlassPlate>("ArctosConsole", 1, 0, "GlassPlate");

    Settings settings;
    if (settings.logging())
        Log::setEnabled(true);
    QObject::connect(&settings, &Settings::settingsChanged, &settings, [&settings, forceLogging]() {
        Log::setEnabled(forceLogging || settings.logging());
    });
    Controls controls;
    controls.setOverlayMode(useOverlayMode());
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("settings"), &settings);
    engine.rootContext()->setContextProperty(QStringLiteral("controls"), &controls);
    engine.load(QUrl(QStringLiteral("qrc:/qml/main.qml")));
    if (engine.rootObjects().isEmpty())
        return -1;

    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
    if (window) {
        controls.setRoot(window);
        window->setFlag(Qt::FramelessWindowHint);
        window->setFlag(Qt::WindowStaysOnTopHint);
        window->setColor(controls.overlayMode() ? Qt::transparent
                                                : QColor(settings.background()));
        controls.prepareShow();
        window->connect(window, &QQuickWindow::visibleChanged, window,
                        [window, &controls](bool visible) {
            if (!visible)
                return;
            controls.prepareShow();
            window->raise();
            window->requestActivate();
        });
        // Layer-shell is only valid on compositors that implement it. Calling
        // Window::get() on GNOME leaves the xdg surface in a broken state.
        if (!controls.overlayMode()) {
            auto *ls = LayerShellQt::Window::get(window);
            ls->setAnchors(LayerShellQt::Window::AnchorTop);
            ls->setExclusiveZone(0);
            ls->setLayer(LayerShellQt::Window::LayerOverlay);
            ls->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityOnDemand);
            ls->setWantsToBeOnActiveScreen(true);
            ls->setScope(QStringLiteral("arctosconsole"));
        }
    }

    GlobalShortcuts shortcuts;
    shortcuts.setShortcut(settings.toggleShortcut());
    QObject::connect(&settings, &Settings::settingsChanged, &shortcuts, [&]() {
        shortcuts.setShortcut(settings.toggleShortcut());
    });
    QObject::connect(&shortcuts, &GlobalShortcuts::activated, &controls, &Controls::toggleDrawer);
    QTimer::singleShot(0, &shortcuts, &GlobalShortcuts::start);

    if (toggleRequested)
        controls.toggleDrawer();

    if (qEnvironmentVariableIsEmpty("ARCTOS_CAPTURE") == false) {
        qDebug() << "capture: armed";
        QTimer::singleShot(1500, [&engine, &controls]() {
            qDebug() << "capture: fired";
            QDir().mkpath(QStringLiteral("/tmp/opencode/capture"));
            auto *win = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
            qDebug() << "capture: win" << (win ? "ok" : "null");
            if (!win) {
                QCoreApplication::quit();
                return;
            }
            if (!controls.drawerOpen())
                controls.toggleDrawer();
            win->setVisible(true);
            win->raise();
            win->requestActivate();
            for (int i = 0; i < 30 && win->grabWindow().isNull(); ++i) {
                QThread::msleep(100);
                QCoreApplication::processEvents();
            }
            // Give the drawer animation and first shell paint time to land.
            for (int i = 0; i < 20; ++i) {
                QThread::msleep(100);
                QCoreApplication::processEvents();
            }
            const QImage img = win->grabWindow();
            bool ok = img.isNull() ? false : img.save(QStringLiteral("/tmp/opencode/capture/main.png"));
            if (!img.isNull())
                img.scaled(img.width() / 2, img.height() / 2, Qt::KeepAspectRatio).save(QStringLiteral("/tmp/opencode/capture/main_small.png"));
            qDebug() << "capture: null" << img.isNull() << "saved" << ok << img.size();
            QFile diag(QStringLiteral("/tmp/opencode/capture/diag.txt"));
            if (diag.open(QIODevice::WriteOnly | QIODevice::Text)) {
                QTextStream out(&diag);
                auto screen = win->screen() ? win->screen() : QGuiApplication::primaryScreen();
                out << "pos " << win->position().x() << "," << win->position().y()
                    << " size " << win->size().width() << "," << win->height()
                    << " screen " << screen->geometry().width() << "," << screen->geometry().height()
                    << " dpr " << win->devicePixelRatio() << "\n";
            }
            QCoreApplication::quit();
        });
    }

    // Tray icon replaces the old widget.qml window: the popup proved unreliable
    // for key focus on Wayland compositors, and the indicator menu drives the same
    // Controls slots the widget buttons used.
    auto tray = new QSystemTrayIcon(&controls);
    QIcon icon = QIcon::fromTheme(QStringLiteral("utilities-terminal"));
    if (icon.isNull())
        icon = QIcon::fromTheme(QStringLiteral("org.gnome.Terminal"));
    tray->setIcon(icon);
    tray->setToolTip(QStringLiteral("ArctosConsole"));
    auto *menu = new QMenu;
    menu->addAction(QStringLiteral("Toggle drawer"), &controls, &Controls::toggleDrawer);
    menu->addAction(QStringLiteral("Settings"), &controls, &Controls::openSettings);
    menu->addAction(QStringLiteral("Quit"), &controls, &Controls::quit);
    tray->setContextMenu(menu);
    tray->show();

    // Listen for toggle commands from `arctosconsole toggle`. Only unlink a
    // stale socket after listen fails: removing a live instance's socket makes
    // later toggles start a second hidden daemon instead of showing the drawer.
    QLocalServer server;
    bool listening = server.listen(QStringLiteral("arctosconsole"));
    if (!listening) {
        QLocalServer::removeServer(QStringLiteral("arctosconsole"));
        for (int attempt = 0; attempt < 10 && !listening; ++attempt) {
            listening = server.listen(QStringLiteral("arctosconsole"));
            if (!listening)
                QThread::msleep(100);
        }
    }
    if (!listening)
        fprintf(stderr, "toggle server not listening: %s\n", qPrintable(server.errorString()));
    QObject::connect(&server, &QLocalServer::newConnection, [&server, &controls, &engine]() {
        QLocalSocket *conn = server.nextPendingConnection();
        if (!conn)
            return;
        conn->waitForReadyRead(100);
        const QByteArray cmd = conn->readLine();
        if (cmd.contains("toggle")) {
            controls.toggleDrawer();
            auto *w = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
            qDebug() << "toggle: drawer" << (controls.drawerOpen() ? "open" : "closed")
                     << "win visible" << (w ? w->isVisible() : false) << "size"
                     << (w ? QString("%1x%2").arg(w->width()).arg(w->height()) : QStringLiteral("?"));
        } else if (cmd.contains("settings")) {
            controls.openSettings();
        }
        conn->deleteLater();
    });

    return app.exec();
}
