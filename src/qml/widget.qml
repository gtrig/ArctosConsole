import QtQuick

// Small persistent widget pinned to the top-right corner.
// Positioned from C++ (main.cpp); buttons drive the Controls controller.
// Glyphs are chosen for DejaVu Sans Mono coverage: v (toggle), o (settings), x (quit).
Window {
    id: widget
    width: 148
    height: 34
    color: "#1a1b26"
    flags: Qt.FramelessWindowHint | Qt.Tool | Qt.WindowStaysOnTopHint
    visible: true

    Rectangle {
        anchors.fill: parent
        anchors.margins: 2
        radius: 8
        color: "#1a1b26"
        border.color: "#313244"
        border.width: 1

        Row {
            anchors.centerIn: parent
            spacing: 4

            // Each button is a 40x30 hit target with a hover highlight and a tooltip.
            Rectangle {
                width: 40
                height: 30
                radius: 6
                color: areaToggle.pressed ? "#414357" : areaToggle.containsMouse ? "#313244" : "transparent"
                tooltip: "Toggle drawer"

                Text {
                    anchors.centerIn: parent
                    text: "v"
                    color: "#c0caf5"
                    font.pixelSize: 15
                }
                MouseArea {
                    id: areaToggle
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: controls.toggleDrawer()
                }
            }

            Rectangle {
                width: 40
                height: 30
                radius: 6
                color: areaSettings2.pressed ? "#414357" : areaSettings2.containsMouse ? "#313244" : "transparent"
                tooltip: "Open settings"

                Text {
                    anchors.centerIn: parent
                    text: "o"
                    color: "#c0caf5"
                    font.pixelSize: 15
                }
                MouseArea {
                    id: areaSettings2
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: controls.openSettings()
                }
            }

            Rectangle {
                width: 40
                height: 30
                radius: 6
                color: areaQuit.pressed ? "#414357" : areaQuit.containsMouse ? "#313244" : "transparent"
                tooltip: "Quit"

                Text {
                    anchors.centerIn: parent
                    text: "x"
                    color: "#9e83bb"
                    font.pixelSize: 15
                }
                MouseArea {
                    id: areaQuit
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: controls.quit()
                }
            }
        }
    }
}