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

#include "Controls.h"
#include "LayerShellQt.h"
#include "SessionManager.h"
#include "Settings.h"
#include "TerminalView.h"
#include "VTermBridge.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("arctosconsole"));

    // Toggle mode: talk to a running instance and exit.
    if (argc > 1 && QString::fromLocal8Bit(argv[1]) == QLatin1String("toggle")) {
        QLocalSocket sock;
        sock.connectToServer(QStringLiteral("arctosconsole"));
        if (sock.waitForConnected(300)) {
            sock.write("toggle\n");
            sock.flush();
            return 0;
        }
        // Not running yet: fall through and start normally.
    }

    qmlRegisterType<VTermBridge>("ArctosConsole", 1, 0, "VTermBridge");
    qmlRegisterType<TerminalView>("ArctosConsole", 1, 0, "TerminalView");
    qmlRegisterType<SessionManager>("ArctosConsole", 1, 0, "SessionManager");

    Settings settings;
    Controls controls;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("settings"), &settings);
    engine.rootContext()->setContextProperty(QStringLiteral("controls"), &controls);
    engine.load(QUrl(QStringLiteral("qrc:/qml/main.qml")));
    if (engine.rootObjects().isEmpty())
        return -1;

    auto placeTopCenter = [](QWindow *win) {
        // The cursor's screen, not the primary one — with multiple monitors the
        // window must appear above where the user is working.
        QScreen *screen = QGuiApplication::screenAt(QCursor::pos());
        if (!screen)
            screen = QGuiApplication::primaryScreen();
        if (screen)
            win->setPosition(QPoint(screen->geometry().center().x() - win->width() / 2,
                                    screen->geometry().top()));
    };

    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
    if (window) {
        controls.setRoot(window);
        window->setFlag(Qt::FramelessWindowHint);
        placeTopCenter(window);
        // Position set before mapping is often ignored by compositors;
        // reapply once the window is actually on screen.
        window->connect(window, &QQuickWindow::beforeRendering, [window, placeTopCenter]() {
            placeTopCenter(window);
        });
        // On layer-shell compositors (Hyprland/niri/sway) this makes the window
        // a real layer surface; elsewhere the calls are harmless no-ops.
        auto *ls = LayerShellQt::Window::get(window);
        ls->setAnchors(LayerShellQt::Window::AnchorTop);
        ls->setLayer(LayerShellQt::Window::LayerBackground);
        ls->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityOnDemand);
        ls->setScope(QStringLiteral("arctosconsole"));
    }

    if (qEnvironmentVariableIsEmpty("ARCTOS_CAPTURE") == false) {
        qDebug() << "capture: armed";
        QTimer::singleShot(1500, [&engine]() {
            qDebug() << "capture: fired";
            QDir().mkpath(QStringLiteral("/tmp/opencode/capture"));
            auto *w = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
            qDebug() << "capture: win" << (w ? "ok" : "null");
            auto *win = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
            if (!win) {
                QCoreApplication::quit();
                return;
            }
            // The root window starts hidden; show it so the drop animations
            // run, then pump until a frame has actually rendered — on Wayland the
            // grab returns null until the first frame completes.
            win->setVisible(true);
            win->raise();
            win->requestActivate();
            for (int i = 0; i < 30 && win->grabWindow().isNull(); ++i) {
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
                auto screen = QGuiApplication::primaryScreen();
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

    // Listen for toggle commands from `arctosconsole toggle`. A stale socket
    // file left by a crashed instance can block listen; remove it once, then retry.
    QLocalServer server;
    QLocalServer::removeServer(QStringLiteral("arctosconsole"));
    bool listening = false;
    for (int attempt = 0; attempt < 10 && !listening; ++attempt) {
        listening = server.listen(QStringLiteral("arctosconsole"));
        if (!listening)
            QThread::msleep(100);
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
        }
        conn->deleteLater();
    });

    return app.exec();
}