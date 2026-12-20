import QtQuick
import QtQuick.Window
import QtQuick.Layouts
import ArctosConsole 1.0

Window {
    id: root
    width: targetWidth
    // Non-zero initial height: zero-area surfaces are dropped by the
    // compositor on map, so the drop animation would never run.
    height: targetHeight
    property int targetHeight: settings.drawerSizeMode === "fixed"
        ? settings.drawerFixedHeight
        : Math.round(Screen.height * settings.drawerPercentHeight / 100)
    property int targetWidth: settings.drawerSizeMode === "fixed"
        ? settings.drawerFixedWidth
        : Math.round(Screen.width * settings.drawerPercentWidth / 100)
    property bool settingsOpen: false
    visible: false
    color: settings.backgroundMode === "image" ? "#000000" : settings.background
    title: "ArctosConsole"
    opacity: settings.backgroundMode === "image" ? settings.backgroundOpacity / 100 : 1

    // Background layer: solid color, or an image when background mode is "image".
    Rectangle {
        anchors.fill: parent
        color: settings.background
        visible: settings.backgroundMode !== "image"
    }
    Image {
        anchors.fill: parent
        // Plain paths resolve against the qrc base; normalize to a file URL.
        source: settings.backgroundImage === "" ? ""
            : settings.backgroundImage.startsWith("file:") ? settings.backgroundImage
            : "file://" + settings.backgroundImage
        fillMode: Image.PreserveAspectCrop
        visible: settings.backgroundMode === "image" && settings.backgroundImage !== ""
        opacity: settings.backgroundOpacity / 100
    }

    // On compositors with wl-layer-shell (Hyprland/niri/sway) the window becomes
    // a real layer surface anchored to the top edge; on Mutter the layer-shell
    // settings are simply ignored and it behaves as a normal frameless tool window.
    // Configured from C++ (see LayerShellQt::Window::get in main.cpp).

    SessionManager { id: sessions }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        StackLayout {
            currentIndex: sessions.currentIndex
            Repeater {
                model: sessions.sessions
                delegate: Item {
                    required property var modelData
                    width: parent.width
                    height: parent.height

                    TerminalView {
                        anchors.left: parent.left
                        anchors.top: parent.top
                        width: parent.width - 6
                        height: parent.height
                        bridge: modelData.bridge
                        background: settings.backgroundMode === "image" ? "transparent" : settings.background
                        font.family: settings.fontFamily
                        font.pixelSize: settings.fontPixelSize
                        focus: true
                        Keys.onPressed: (event) => modelData.bridge.sendKey(event.key, event.modifiers, event.text)
                    }

                    Rectangle {
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.bottom: parent.bottom
                        width: 4
                        radius: 2
                        color: "#313244"
                        visible: modelData.bridge.totalLines > modelData.bridge.rows
                        height: parent.height * (modelData.bridge.rows / Math.max(1, modelData.bridge.totalLines))
                    }
                }
            }
        }

        RowLayout {
            height: 40
            spacing: 6

            Repeater {
                model: sessions.sessions
                delegate: Rectangle {
                    required property var modelData
                    width: 120
                    height: 28
                    radius: 4
                    color: modelData.index === sessions.currentIndex ? "#313244" : "#2a2b3c"

                    Text {
                        anchors.centerIn: parent
                        text: modelData.title || "Tab"
                        color: modelData.index === sessions.currentIndex ? "#c0caf5" : "#a9b1d0"
                        font.pixelSize: 11
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: sessions.currentIndex = modelData.index
                    }
                }
            }

            Item { Layout.fillWidth: true }

            Rectangle {
                width: 36
                height: 28
                radius: 4
                color: areaAdd.pressed ? "#414357" : areaAdd.containsMouse ? "#313244" : "transparent"

                Text {
                    anchors.centerIn: parent
                    text: "+"
                    color: "#c0caf5"
                    font.pixelSize: 15
                }
                MouseArea {
                    id: areaAdd
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: sessions.addSession()
                }
            }

            Rectangle {
                width: 76
                height: 28
                radius: 4
                color: areaSettings.pressed ? "#414357" : areaSettings.containsMouse ? "#313244" : "transparent"

                Text {
                    anchors.centerIn: parent
                    text: "Settings"
                    color: "#c0caf5"
                    font.pixelSize: 11
                }
                MouseArea {
                    id: areaSettings
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: controls.openSettings()
                }
            }
        }
    }

    Loader {
        id: settingsLoader
        anchors.fill: parent
        active: controls.settingsOpen
        source: "qrc:/qml/settings.qml"
        z: 10
        onLoaded: {
            item.sessions = sessions;
            item.onClose = () => controls.closeSettings();
        }
    }

    PropertyAnimation on height {
        id: dropAnim
        from: 0
        to: root.targetHeight
        duration: 180
        easing.type: Easing.OutCubic
    }

    PropertyAnimation on width {
        id: dropAnimWidth
        from: Screen.width
        to: root.targetWidth
        duration: 180
        easing.type: Easing.OutCubic
    }

    PropertyAnimation on height {
        id: hideAnim
        to: 0
        duration: 160
        easing.type: Easing.InCubic
        onFinished: root.visible = false
    }

    property bool wasActive: false
    // Hide only when the window truly loses focus after having been active;
    // a window that shows without ever becoming active (common on Wayland when
    // focus follows another surface) must not be hidden by its own animation.
    onActiveChanged: {
        if (active)
            wasActive = true;
        else if (wasActive && visible && !hideAnim.running)
            hideAnim.start();
    }
    onVisibilityChanged: if (visible) dropAnim.start()
    Component.onCompleted: dropAnim.start()
}