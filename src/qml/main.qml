import QtQuick.Window
import QtQuick
import ArctosConsole 1.0

Window {
    id: root
    width: 900
    height: 520
    visible: true
    color: "#1a1b26"
    title: "ArctosConsole"

    VTermBridge { id: bridge }

    TerminalView {
        anchors.fill: parent
        bridge: bridge
        font.family: "Monospace"
        font.pixelSize: 14
        Keys.onPressed: (event) => bridge.sendKey(event.key, event.modifiers)
    }

    Component.onCompleted: bridge.start()
}