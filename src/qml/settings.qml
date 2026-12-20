import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: page
    width: 520
    height: 600
    color: "#1a1b26"
    border.color: "#313244"
    border.width: 1
    focus: true

    property var sessions
    property var onClose
    property bool capturingShortcut: false
    property string captureHint: ""
    property int screenW: controls.screenWidth > 0 ? controls.screenWidth : 1920
    property int screenH: controls.screenHeight > 0 ? controls.screenHeight : 1080
    property int settingsRevision: 0
    readonly property int labelWidth: 148

    Connections {
        target: settings
        function onSettingsChanged() { page.settingsRevision++ }
    }

    Keys.onPressed: (event) => {
        if (event.key === Qt.Key_Escape) {
            if (capturingShortcut) {
                capturingShortcut = false;
                captureHint = "";
            }
            else if (onClose)
                onClose();
            event.accepted = true;
        }
    }

    function applyHistory() {
        if (!sessions)
            return;
        for (var i = 0; i < sessions.sessions.length; ++i)
            sessions.sessions[i].bridge.historyLines = settings.historyLines;
    }

    Flickable {
        id: flick
        anchors.fill: parent
        anchors.rightMargin: 10
        contentWidth: width
        contentHeight: form.implicitHeight + 32
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        ScrollBar.vertical: ScrollBar {
            policy: flick.contentHeight > flick.height ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
        }

        ColumnLayout {
            id: form
            x: 16
            y: 16
            width: parent.width - 32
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
                    Layout.preferredWidth: page.labelWidth
                    horizontalAlignment: Text.AlignRight
                    verticalAlignment: Text.AlignVCenter
                }
                ComboBox {
                    Layout.fillWidth: true
                    Layout.minimumHeight: 34
                    model: settings.fontFamilies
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
                    Layout.preferredWidth: page.labelWidth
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
                    text: "ls -la"
                    color: "#7aa2f7"
                    font: settings.font
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                Text {
                    text: "Toggle shortcut"
                    color: "#c0caf5"
                    Layout.preferredWidth: page.labelWidth
                    horizontalAlignment: Text.AlignRight
                    verticalAlignment: Text.AlignVCenter
                }
                Button {
                    id: shortcutButton
                    Layout.fillWidth: true
                    Layout.minimumHeight: 34
                    text: {
                        if (!page.capturingShortcut)
                            return settings.toggleShortcut
                        return page.captureHint !== "" ? page.captureHint : "Press a shortcut…"
                    }
                    focus: page.capturingShortcut
                    onClicked: {
                        page.capturingShortcut = true
                        page.captureHint = ""
                        shortcutButton.forceActiveFocus()
                    }
                    Keys.onPressed: (event) => {
                        if (!page.capturingShortcut)
                            return
                        if (event.key === Qt.Key_Escape) {
                            page.capturingShortcut = false
                            page.captureHint = ""
                            event.accepted = true
                            return
                        }
                        page.captureHint = settings.shortcutPreview(event.modifiers)
                        const name = settings.shortcutFromKey(event.key, event.modifiers)
                        if (name === "") {
                            event.accepted = true
                            return
                        }
                        settings.toggleShortcut = name
                        page.capturingShortcut = false
                        page.captureHint = ""
                        event.accepted = true
                    }
                    Keys.onReleased: (event) => {
                        if (!page.capturingShortcut)
                            return
                        page.captureHint = settings.shortcutPreview(event.modifiers)
                        event.accepted = true
                    }
                }
            }

            Text {
                text: "Key or combination. Also updates the system shortcut. Esc cancels."
                color: "#565f89"
                font.pixelSize: 11
                Layout.fillWidth: true
                Layout.leftMargin: page.labelWidth + 10
                wrapMode: Text.Wrap
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                Text {
                    text: "History lines"
                    color: "#c0caf5"
                    Layout.preferredWidth: page.labelWidth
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
                    Layout.preferredWidth: page.labelWidth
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
                    onActivated: {
                        settings.shell = "/bin/" + currentText
                        if (page.sessions)
                            page.sessions.restartAll()
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                Text {
                    text: "Size mode"
                    color: "#c0caf5"
                    Layout.preferredWidth: page.labelWidth
                    horizontalAlignment: Text.AlignRight
                    verticalAlignment: Text.AlignVCenter
                }
                ComboBox {
                    Layout.fillWidth: true
                    Layout.minimumHeight: 34
                    model: ["fixed", "percent"]
                    currentIndex: model.indexOf(settings.drawerSizeMode) >= 0 ? model.indexOf(settings.drawerSizeMode) : 0
                    onActivated: settings.drawerSizeMode = currentText
                }
            }

            Text {
                text: {
                    page.settingsRevision;
                    return "Applied size: " + settings.resolvedWidth(page.screenW) + " × " + settings.resolvedHeight(page.screenH) + " px";
                }
                color: "#7aa2f7"
                font.pixelSize: 11
                Layout.fillWidth: true
                Layout.leftMargin: page.labelWidth + 10
                wrapMode: Text.Wrap
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                visible: settings.drawerSizeMode === "fixed"

                Text {
                    text: "Drawer height"
                    color: "#c0caf5"
                    Layout.preferredWidth: page.labelWidth
                    horizontalAlignment: Text.AlignRight
                    verticalAlignment: Text.AlignVCenter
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
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                visible: settings.drawerSizeMode === "fixed"

                Text {
                    text: "Drawer width"
                    color: "#c0caf5"
                    Layout.preferredWidth: page.labelWidth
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
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                visible: settings.drawerSizeMode === "percent"

                Text {
                    text: "Drawer height"
                    color: "#c0caf5"
                    Layout.preferredWidth: page.labelWidth
                    horizontalAlignment: Text.AlignRight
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
                    text: "%  (≥ 200 px)"
                    color: "#565f89"
                    font.pixelSize: 11
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                visible: settings.drawerSizeMode === "percent"

                Text {
                    text: "Drawer width"
                    color: "#c0caf5"
                    Layout.preferredWidth: page.labelWidth
                    horizontalAlignment: Text.AlignRight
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
                    text: "%  (≥ 200 px)"
                    color: "#565f89"
                    font.pixelSize: 11
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                Text {
                    text: "Background"
                    color: "#c0caf5"
                    Layout.preferredWidth: page.labelWidth
                    horizontalAlignment: Text.AlignRight
                    verticalAlignment: Text.AlignVCenter
                }
                ComboBox {
                    Layout.preferredWidth: 120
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
                visible: settings.backgroundMode === "image"

                Text {
                    text: "Background image"
                    color: "#c0caf5"
                    Layout.preferredWidth: page.labelWidth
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
                    Layout.preferredWidth: page.labelWidth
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

            Button {
                text: "Close"
                Layout.alignment: Qt.AlignHCenter
                Layout.minimumWidth: 120
                Layout.minimumHeight: 36
                onClicked: if (onClose) onClose()
            }
        }
    }

    Component.onCompleted: applyHistory()
}
