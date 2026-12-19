import QtQuick
import QtQuick.Window
import ArctosConsole 1.0

Window {
    id: root
    width: 900
    height: 0
    property int targetHeight: 520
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

    PropertyAnimation on height {
        id: dropAnim
        from: 0
        to: root.targetHeight
        duration: 180
        easing.type: Easing.OutCubic
    }

    onVisibilityChanged: if (visible) dropAnim.start()
    Component.onCompleted: {
        bridge.start()
        dropAnim.start()
    }
}