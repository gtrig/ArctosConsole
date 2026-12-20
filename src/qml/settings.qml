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
    property bool pickingColor: false
    property string captureHint: ""
    property real pickHue: 0
    property real pickSat: 0
    property real pickVal: 0
    property bool syncingPicker: false
    property int screenW: controls.screenWidth > 0 ? controls.screenWidth : 1920
    property int screenH: controls.screenHeight > 0 ? controls.screenHeight : 1080
    property int settingsRevision: 0
    readonly property int labelWidth: 148
    readonly property var effectChoices: [
        { key: "none", label: "None" },
        { key: "frosted", label: "Frosted glass" },
        { key: "clear", label: "Clear glass" },
        { key: "refraction", label: "Refraction" },
        { key: "ripple", label: "Ripple" },
        { key: "grain", label: "Film grain" },
        { key: "vignette", label: "Vignette" },
        { key: "chromatic", label: "Chromatic edge" },
        { key: "scanlines", label: "Scanlines" }
    ]

    function effectIndex(key) {
        for (let i = 0; i < effectChoices.length; ++i) {
            if (effectChoices[i].key === key)
                return i;
        }
        return 0;
    }

    Connections {
        target: settings
        function onSettingsChanged() {
            page.settingsRevision++;
            if (page.pickingColor && !page.syncingPicker)
                page.syncPickerFromSettings();
        }
    }

    Keys.onPressed: (event) => {
        if (event.key === Qt.Key_Escape) {
            if (capturingShortcut) {
                capturingShortcut = false;
                captureHint = "";
            } else if (pickingColor) {
                pickingColor = false;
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

    function rgbToHsv(color) {
        const r = color.r;
        const g = color.g;
        const b = color.b;
        const max = Math.max(r, g, b);
        const min = Math.min(r, g, b);
        const delta = max - min;
        let hue = 0;
        if (delta !== 0) {
            if (max === r)
                hue = ((g - b) / delta) % 6;
            else if (max === g)
                hue = (b - r) / delta + 2;
            else
                hue = (r - g) / delta + 4;
            hue *= 60;
            if (hue < 0)
                hue += 360;
        }
        return { h: hue, s: max === 0 ? 0 : delta / max, v: max };
    }

    function hsvToColor(hue, sat, val) {
        const chroma = val * sat;
        const x = chroma * (1 - Math.abs((hue / 60) % 2 - 1));
        const m = val - chroma;
        let r = 0;
        let g = 0;
        let b = 0;
        if (hue < 60) { r = chroma; g = x; }
        else if (hue < 120) { r = x; g = chroma; }
        else if (hue < 180) { g = chroma; b = x; }
        else if (hue < 240) { g = x; b = chroma; }
        else if (hue < 300) { r = x; b = chroma; }
        else { r = chroma; b = x; }
        return Qt.rgba(r + m, g + m, b + m, 1);
    }

    function colorHex(color) {
        function channel(value) {
            const text = Math.round(value * 255).toString(16);
            return text.length === 1 ? "0" + text : text;
        }
        return "#" + channel(color.r) + channel(color.g) + channel(color.b);
    }

    function syncPickerFromSettings() {
        const hsv = rgbToHsv(settings.background);
        syncingPicker = true;
        pickHue = hsv.h;
        pickSat = hsv.s;
        pickVal = hsv.v;
        syncingPicker = false;
        if (hexField)
            hexField.text = colorHex(settings.background);
    }

    function applyPickerColor() {
        if (syncingPicker)
            return;
        syncingPicker = true;
        settings.background = hsvToColor(pickHue, pickSat, pickVal);
        syncingPicker = false;
        if (hexField)
            hexField.text = colorHex(settings.background);
    }

    function applyHexColor(text) {
        const value = text.trim();
        if (!/^#[0-9a-fA-F]{6}$/.test(value)) {
            hexField.text = colorHex(settings.background);
            return;
        }
        settings.background = value;
        syncPickerFromSettings();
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
                    id: currentSwatch
                    Layout.preferredWidth: 34
                    Layout.preferredHeight: 34
                    radius: 4
                    color: settings.background
                    border.color: page.pickingColor ? "#7aa2f7" : "#c0caf5"
                    border.width: 1
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            page.pickingColor = !page.pickingColor;
                            if (page.pickingColor)
                                page.syncPickerFromSettings();
                        }
                    }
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
                        onClicked: {
                            settings.background = "#28344a";
                            if (page.pickingColor)
                                page.syncPickerFromSettings();
                        }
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
                        onClicked: {
                            settings.background = "#1a1b26";
                            if (page.pickingColor)
                                page.syncPickerFromSettings();
                        }
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.leftMargin: page.labelWidth + 10
                spacing: 8
                visible: page.pickingColor && settings.backgroundMode === "color"

                Rectangle {
                    id: svPad
                    Layout.fillWidth: true
                    Layout.preferredHeight: 140
                    radius: 4
                    clip: true
                    color: page.hsvToColor(page.pickHue, 1, 1)

                    Rectangle {
                        anchors.fill: parent
                        gradient: Gradient {
                            orientation: Gradient.Horizontal
                            GradientStop { position: 0; color: "#ffffff" }
                            GradientStop { position: 1; color: "#00ffffff" }
                        }
                    }
                    Rectangle {
                        anchors.fill: parent
                        gradient: Gradient {
                            GradientStop { position: 0; color: "#00000000" }
                            GradientStop { position: 1; color: "#000000" }
                        }
                    }
                    Rectangle {
                        width: 12
                        height: 12
                        radius: 6
                        color: "transparent"
                        border.color: "#ffffff"
                        border.width: 2
                        x: Math.max(0, Math.min(svPad.width - width, page.pickSat * svPad.width - width / 2))
                        y: Math.max(0, Math.min(svPad.height - height, (1 - page.pickVal) * svPad.height - height / 2))
                    }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.CrossCursor
                        function pick(mouse) {
                            page.pickSat = Math.max(0, Math.min(1, mouse.x / Math.max(1, svPad.width)));
                            page.pickVal = Math.max(0, Math.min(1, 1 - mouse.y / Math.max(1, svPad.height)));
                            page.applyPickerColor();
                        }
                        onPressed: (mouse) => pick(mouse)
                        onPositionChanged: (mouse) => {
                            if (pressed)
                                pick(mouse);
                        }
                    }
                }

                Item {
                    id: hueBar
                    Layout.fillWidth: true
                    Layout.preferredHeight: 16

                    Row {
                        anchors.fill: parent
                        Repeater {
                            model: 36
                            delegate: Rectangle {
                                required property int index
                                width: hueBar.width / 36
                                height: hueBar.height
                                color: page.hsvToColor(index * 10, 1, 1)
                            }
                        }
                    }
                    Rectangle {
                        width: 4
                        height: parent.height + 4
                        radius: 2
                        color: "#c0caf5"
                        x: Math.max(0, Math.min(parent.width - width, (page.pickHue / 360) * parent.width - width / 2))
                        y: -2
                    }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        function pick(mouse) {
                            page.pickHue = Math.max(0, Math.min(359.9, (mouse.x / Math.max(1, hueBar.width)) * 360));
                            page.applyPickerColor();
                        }
                        onPressed: (mouse) => pick(mouse)
                        onPositionChanged: (mouse) => {
                            if (pressed)
                                pick(mouse);
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    Text {
                        text: "Hex"
                        color: "#c0caf5"
                        font.pixelSize: 12
                    }
                    TextField {
                        id: hexField
                        Layout.preferredWidth: 110
                        Layout.minimumHeight: 32
                        text: page.colorHex(settings.background)
                        color: "#c0caf5"
                        font.pixelSize: 12
                        selectByMouse: true
                        background: Rectangle { radius: 4; color: "#24253a"; border.color: "#313244"; border.width: 1 }
                        onEditingFinished: page.applyHexColor(text)
                        Keys.onReturnPressed: page.applyHexColor(text)
                    }
                    Rectangle {
                        Layout.preferredWidth: 32
                        Layout.preferredHeight: 32
                        radius: 4
                        color: settings.background
                        border.color: "#313244"
                        border.width: 1
                    }
                    Item { Layout.fillWidth: true }
                }

                Text {
                    text: "Click the current swatch to close the picker."
                    color: "#565f89"
                    font.pixelSize: 11
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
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

            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                Text {
                    text: "Background effect"
                    color: "#c0caf5"
                    Layout.preferredWidth: page.labelWidth
                    horizontalAlignment: Text.AlignRight
                    verticalAlignment: Text.AlignVCenter
                }
                ComboBox {
                    Layout.fillWidth: true
                    Layout.minimumHeight: 34
                    model: page.effectChoices
                    textRole: "label"
                    currentIndex: {
                        page.settingsRevision;
                        return page.effectIndex(settings.backgroundEffect);
                    }
                    onActivated: settings.backgroundEffect = page.effectChoices[currentIndex].key
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                Text {
                    text: "Effect strength"
                    color: "#c0caf5"
                    Layout.preferredWidth: page.labelWidth
                    horizontalAlignment: Text.AlignRight
                    verticalAlignment: Text.AlignVCenter
                }
                Slider {
                    id: effectSlider
                    Layout.fillWidth: true
                    Layout.preferredHeight: 24
                    from: 0
                    to: 100
                    enabled: settings.backgroundEffect !== "none"
                    value: settings.backgroundEffectStrength
                    onMoved: settings.backgroundEffectStrength = value
                }
                Text {
                    text: Math.round(effectSlider.value) + "%"
                    color: "#7aa2f7"
                    Layout.preferredWidth: 44
                }
            }

            Text {
                text: "Effects apply to the drawer background. Blurring the live desktop behind a transparent drawer depends on the compositor."
                color: "#565f89"
                font.pixelSize: 11
                Layout.fillWidth: true
                Layout.leftMargin: page.labelWidth + 10
                wrapMode: Text.Wrap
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
