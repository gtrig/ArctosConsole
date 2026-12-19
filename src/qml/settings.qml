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
        anchors.margins: 14
        spacing: 10

        Text {
            text: "Settings"
            color: "#c0caf5"
            font.pixelSize: 16
            Layout.alignment: Qt.AlignHCenter
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: "Font"
                color: "#c0caf5"
                Layout.preferredWidth: 90
            }
            ComboBox {
                Layout.fillWidth: true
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
            spacing: 8

            Text {
                text: "Font size"
                color: "#c0caf5"
                Layout.preferredWidth: 90
            }
            SpinBox {
                from: 8
                to: 40
                Layout.preferredWidth: 120
                value: settings.fontPixelSize
                onValueModified: settings.fontPixelSize = value
            }
            Text {
                text: "Preview: ls -la"
                color: "#7aa2f7"
                font.family: settings.fontFamily
                font.pixelSize: settings.fontPixelSize
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: "History lines"
                color: "#c0caf5"
                Layout.preferredWidth: 90
            }
            SpinBox {
                from: 100
                to: 10000
                stepSize: 100
                Layout.preferredWidth: 120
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
            onClicked: if (onClose) onClose()
        }
    }

    Component.onCompleted: applyHistory()
}