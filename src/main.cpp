#include <QGuiApplication>
#include <QPoint>
#include <QScreen>
#include <QWindow>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQmlContext>
#include <QThread>
#include <QTimer>
#include <QLocalServer>
#include <QLocalSocket>
#include <QQuickWindow>

#include "Controls.h"
#include "LayerShellQt.h"
#include "SessionManager.h"
#include "Settings.h"
#include "TerminalView.h"
#include "VTermBridge.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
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
        if (auto screen = QGuiApplication::primaryScreen())
            win->setPosition(QPoint(screen->geometry().center().x() - win->width() / 2,
                                        screen->geometry().top()));
    };

    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
    if (window) {
        controls.setRoot(window);
        window->setFlag(Qt::FramelessWindowHint);
        window->setFlag(Qt::Tool);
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

    // Persistent widget window pinned to the top-right corner.
    QQuickWindow *widgetWindow = nullptr;
    auto placeWidget = [](QWindow *win) {
        if (auto screen = QGuiApplication::primaryScreen())
            win->setPosition(QPoint(screen->geometry().right() - win->width() - 8,
                                      screen->geometry().top() + 4));
    };

    QQmlComponent widgetComp(&engine);
    widgetComp.loadUrl(QUrl(QStringLiteral("qrc:/qml/widget.qml")));
    if (!widgetComp.isReady())
        qWarning() << "widget.qml:" << widgetComp.errorString();
    else if (auto widget = qobject_cast<QQuickWindow *>(widgetComp.create())) {
        widgetWindow = widget;
        controls.setWidget(widget);
        widget->setPosition(QPoint(0, 0)); // replaced by the placement below
        placeWidget(widget);
        // Position set before mapping is often ignored by compositors;
        // reapply once the window is actually on screen (same trick as the drawer).
        widget->connect(widget, &QQuickWindow::beforeRendering, [widget, placeWidget]() {
            placeWidget(widget);
        });
        widget->setVisible(true);
    }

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
    QObject::connect(&server, &QLocalServer::newConnection, [&server, &controls]() {
        QLocalSocket *conn = server.nextPendingConnection();
        if (!conn)
            return;
        conn->waitForReadyRead(100);
        const QByteArray cmd = conn->readLine();
        if (cmd.contains("toggle"))
            controls.toggleDrawer();
        conn->deleteLater();
    });

    // Debug hook: capture the drawer and widget windows via grabFramebuffer
    // and save to /tmp/opencode/, then quit. Used to verify QML rendering headlessly.
    if (argc > 1 && QString::fromLocal8Bit(argv[1]) == QLatin1String("capture")) {
        auto grab = [](QQuickWindow *win, const QString &name) {
            win->grabWindow().save(QStringLiteral("/tmp/opencode/%1.png").arg(name));
        };
        QTimer::singleShot(2500, [&]() {
            controls.toggleDrawer();
            QTimer::singleShot(400, [&]() {
                grab(window, QStringLiteral("shot-drawer"));
                if (widgetWindow)
                    grab(widgetWindow, QStringLiteral("shot-widget"));
                app.quit();
            });
        });
    }

    return app.exec();
}