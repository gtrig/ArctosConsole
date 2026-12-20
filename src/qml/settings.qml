import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: page
    color: "#1a1b26"

    // Set by main.qml's Loader: the session manager and the close callback.
    property var sessions
    property var onClose

    function applyHistory() {
        if (!sessions)
            return;
        for (var i = 0; i < sessions.sessions.length; ++i)
            sessions.sessions[i].bridge.historyLines = settings.historyLines;
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 14

        Text {
            text: "Settings"
            color: "#c0caf5"
            font.pixelSize: 16
            font.bold: true
            Layout.alignment: Qt.AlignHCenter
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Text {
                text: "Font"
                color: "#c0caf5"
                Layout.preferredWidth: 130
                horizontalAlignment: Text.AlignRight
                verticalAlignment: Text.AlignVCenter
            }
            ComboBox {
                Layout.fillWidth: true
                Layout.minimumHeight: 34
                model: ["Monospace", "DejaVu Sans Mono", "Ubuntu Mono", "Noto Sans Mono", "Courier New"]
                currentIndex: {
                    const i = model.indexOf(settings.fontFamily);
                    return i >= 0 ? i : 0;
                }
                onActivated: settings.fontFamily = currentText
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Text {
                text: "Font size"
                color: "#c0caf5"
                Layout.preferredWidth: 130
                horizontalAlignment: Text.AlignRight
                verticalAlignment: Text.AlignVCenter
            }
            SpinBox {
                from: 8
                to: 40
                Layout.preferredWidth: 130
                Layout.minimumHeight: 34
                value: settings.fontPixelSize
                onValueModified: settings.fontPixelSize = value
            }
            Text {
                text: "Preview: ls -la"
                color: "#7aa2f7"
                font.family: settings.fontFamily
                font.pixelSize: settings.fontPixelSize
                Layout.fillWidth: true
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Text {
                text: "History lines"
                color: "#c0caf5"
                Layout.preferredWidth: 130
                horizontalAlignment: Text.AlignRight
                verticalAlignment: Text.AlignVCenter
            }
            SpinBox {
                from: 100
                to: 10000
                stepSize: 100
                Layout.preferredWidth: 130
                Layout.minimumHeight: 34
                value: settings.historyLines
                onValueModified: {
                    settings.historyLines = value;
                    applyHistory();
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Text {
                text: "Shell"
                color: "#c0caf5"
                Layout.preferredWidth: 130
                horizontalAlignment: Text.AlignRight
                verticalAlignment: Text.AlignVCenter
            }
            ComboBox {
                Layout.fillWidth: true
                Layout.minimumHeight: 34
                model: ["bash", "zsh", "fish", "sh"]
                currentIndex: {
                    const i = model.indexOf(settings.shell.replace(/^\/bin\//, ""));
                    return i >= 0 ? i : 0;
                }
                onActivated: settings.shell = "/bin/" + currentText
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Text {
                text: "Drawer size"
                color: "#c0caf5"
                Layout.preferredWidth: 130
                horizontalAlignment: Text.AlignRight
                verticalAlignment: Text.AlignVCenter
            }
            ComboBox {
                Layout.preferredWidth: 130
                Layout.minimumHeight: 34
                model: ["fixed", "percent"]
                currentIndex: model.indexOf(settings.drawerSizeMode) >= 0 ? model.indexOf(settings.drawerSizeMode) : 0
                onActivated: settings.drawerSizeMode = currentText
            }
            SpinBox {
                from: 200
                to: 2000
                stepSize: 20
                Layout.preferredWidth: 130
                Layout.minimumHeight: 34
                value: settings.drawerFixedHeight
                onValueModified: settings.drawerFixedHeight = value
            }
            Text {
                text: "px"
                color: "#565f89"
                font.pixelSize: 11
                Layout.preferredWidth: 28
                verticalAlignment: Text.AlignVCenter
            }
            SpinBox {
                from: 10
                to: 100
                Layout.preferredWidth: 130
                Layout.minimumHeight: 34
                value: settings.drawerPercentHeight
                onValueModified: settings.drawerPercentHeight = value
            }
            Text {
                text: "%"
                color: "#565f89"
                font.pixelSize: 11
                Layout.preferredWidth: 28
                verticalAlignment: Text.AlignVCenter
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Text {
                text: "Drawer width"
                color: "#c0caf5"
                Layout.preferredWidth: 130
                horizontalAlignment: Text.AlignRight
                verticalAlignment: Text.AlignVCenter
            }
            SpinBox {
                from: 200
                to: 3000
                stepSize: 20
                Layout.preferredWidth: 130
                Layout.minimumHeight: 34
                value: settings.drawerFixedWidth
                onValueModified: settings.drawerFixedWidth = value
            }
            Text {
                text: "px"
                color: "#565f89"
                font.pixelSize: 11
                Layout.preferredWidth: 28
                verticalAlignment: Text.AlignVCenter
            }
            SpinBox {
                from: 10
                to: 100
                Layout.preferredWidth: 130
                Layout.minimumHeight: 34
                value: settings.drawerPercentWidth
                onValueModified: settings.drawerPercentWidth = value
            }
            Text {
                text: "%"
                color: "#565f89"
                font.pixelSize: 11
                Layout.preferredWidth: 28
                verticalAlignment: Text.AlignVCenter
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Text {
                text: "Background"
                color: "#c0caf5"
                Layout.preferredWidth: 130
                horizontalAlignment: Text.AlignRight
                verticalAlignment: Text.AlignVCenter
            }
            ComboBox {
                Layout.preferredWidth: 130
                Layout.minimumHeight: 34
                model: ["color", "image"]
                currentIndex: model.indexOf(settings.backgroundMode) >= 0 ? model.indexOf(settings.backgroundMode) : 0
                onActivated: settings.backgroundMode = currentText
            }
            Rectangle {
                Layout.preferredWidth: 34
                Layout.preferredHeight: 34
                radius: 4
                color: settings.background
                border.color: "#313244"
                border.width: 1
            }
            Rectangle {
                Layout.preferredWidth: 34
                Layout.preferredHeight: 34
                radius: 4
                color: "#28344a"
                border.color: settings.background === "#28344a" ? "#c0caf5" : "#313244"
                border.width: 1
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: settings.background = "#28344a"
                }
            }
            Rectangle {
                Layout.preferredWidth: 34
                Layout.preferredHeight: 34
                radius: 4
                color: "#1a1b26"
                border.color: settings.background === "#1a1b26" ? "#c0caf5" : "#313244"
                border.width: 1
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: settings.background = "#1a1b26"
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Text {
                text: "Background image"
                color: "#c0caf5"
                Layout.preferredWidth: 130
                horizontalAlignment: Text.AlignRight
                verticalAlignment: Text.AlignVCenter
            }
            TextField {
                Layout.fillWidth: true
                Layout.minimumHeight: 34
                text: settings.backgroundImage
                onTextEdited: settings.backgroundImage = text
                color: "#c0caf5"
                background: Rectangle { radius: 4; color: "#24253a"; border.color: "#313244"; border.width: 1 }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Text {
                text: "Background opacity"
                color: "#c0caf5"
                Layout.preferredWidth: 130
                horizontalAlignment: Text.AlignRight
                verticalAlignment: Text.AlignVCenter
            }
            Slider {
                id: opacitySlider
                Layout.fillWidth: true
                Layout.preferredHeight: 24
                from: 0
                to: 100
                value: settings.backgroundOpacity
                onMoved: settings.backgroundOpacity = value
            }
            Text {
                text: Math.round(opacitySlider.value) + "%"
                color: "#7aa2f7"
                Layout.preferredWidth: 44
            }
        }

        Item { Layout.fillHeight: true }

        Button {
            text: "Close"
            Layout.alignment: Qt.AlignHCenter
            Layout.minimumWidth: 120
            Layout.minimumHeight: 36
            onClicked: if (onClose) onClose()
        }
    }

    Component.onCompleted: applyHistory()
}