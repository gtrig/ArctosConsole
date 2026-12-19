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
                Layout.preferredWidth: 100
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
                Layout.preferredWidth: 100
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
                Layout.preferredWidth: 100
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