#include <QGuiApplication>
#include <QPoint>
#include <QScreen>
#include <QWindow>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QThread>
#include <QLocalServer>
#include <QLocalSocket>
#include <QQuickWindow>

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
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("settings"), &settings);
    engine.load(QUrl(QStringLiteral("qrc:/qml/main.qml")));
    if (engine.rootObjects().isEmpty())
        return -1;

    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
    if (window) {
        window->setFlag(Qt::FramelessWindowHint);
        window->setFlag(Qt::Tool);
        if (auto *screen = QGuiApplication::primaryScreen()) {
            window->setPosition(QPoint(screen->geometry().center().x() - window->width() / 2,
                                     screen->geometry().top()));
        }
        // On layer-shell compositors (Hyprland/niri/sway) this makes the window
        // a real layer surface; elsewhere the calls are harmless no-ops.
        auto *ls = LayerShellQt::Window::get(window);
        ls->setAnchors(LayerShellQt::Window::AnchorTop);
        ls->setLayer(LayerShellQt::Window::LayerBackground);
        ls->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityOnDemand);
        ls->setScope(QStringLiteral("arctosconsole"));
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
        fprintf(stderr, "toggle server not listening: %s\n", qPrintable(server.errorString()));;
    QObject::connect(&server, &QLocalServer::newConnection, [&server, window]() {
        QLocalSocket *conn = server.nextPendingConnection();
        if (!conn)
            return;
        conn->waitForReadyRead(100);
        const QByteArray cmd = conn->readLine();
        if (cmd.contains("toggle") && window) {
            const bool wasVisible = window->isVisible();
            window->setVisible(!wasVisible);
            qDebug() << "toggle: was" << wasVisible << "now" << window->isVisible();
        }
        conn->deleteLater();
    });

    return app.exec();
}