#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include "VTermBridge.h"
#include "TerminalView.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    qmlRegisterType<VTermBridge>("ArctosConsole", 1, 0, "VTermBridge");
    qmlRegisterType<TerminalView>("ArctosConsole", 1, 0, "TerminalView");

    QQmlApplicationEngine engine;
    engine.addImportPath(qApp->applicationDirPath());
    engine.load(QUrl(QStringLiteral("qrc:/src/qml/main.qml")));
    if (engine.rootObjects().isEmpty())
        return -1;

    return app.exec();
}