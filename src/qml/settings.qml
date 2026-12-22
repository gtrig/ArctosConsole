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
    property int currentTab: 0
    property bool capturingShortcut: false
    property string capturingProperty: ""
    property string captureHint: ""
    property bool pickingColor: false
    property string pickerTarget: "background"
    property real pickHue: 0
    property real pickSat: 0
    property real pickVal: 0
    property bool syncingPicker: false
    property int screenW: controls.screenWidth > 0 ? controls.screenWidth : 1920
    property int screenH: controls.screenHeight > 0 ? controls.screenHeight : 1080
    property int settingsRevision: 0
    readonly property int labelWidth: 148
    readonly property var tabNames: ["General", "Terminal", "Appearance", "Drawer", "Shortcuts", "Panes"]
    readonly property var shortcutGroups: [
        { heading: "Tabs (alternate)", hint: "Click a button, then press a key or combination. Esc cancels.", items: [
            { label: "Previous tab (PageUp)", prop: "tabPageUpShortcut" },
            { label: "Next tab (PageDown)", prop: "tabPageDownShortcut" },
            { label: "New tab (Shift)", prop: "newTabShiftShortcut" }
        ]},
        { heading: "Panes & splits", hint: "Click a button, then press a key or combination. Esc cancels.", items: [
            { label: "Split vertical", prop: "splitVerticalShortcut" },
            { label: "Split horizontal", prop: "splitHorizontalShortcut" },
            { label: "Close pane", prop: "closePaneShortcut" },
            { label: "Next pane", prop: "nextPaneShortcut" },
            { label: "Previous pane", prop: "previousPaneShortcut" },
            { label: "Resize split left", prop: "resizeLeftShortcut" },
            { label: "Resize split right", prop: "resizeRightShortcut" },
            { label: "Resize split up", prop: "resizeUpShortcut" },
            { label: "Resize split down", prop: "resizeDownShortcut" }
        ]},
        { heading: "Clipboard", hint: "Click a button, then press a key or combination. Esc cancels.", items: [
            { label: "Copy selection", prop: "copyShortcut" },
            { label: "Paste", prop: "pasteShortcut" },
            { label: "Paste (Insert)", prop: "pasteInsertShortcut" },
            { label: "Copy (Insert)", prop: "copyInsertShortcut" }
        ]},
        { heading: "Font size", hint: "Click a button, then press a key or combination. Esc cancels.", items: [
            { label: "Increase font size", prop: "fontIncreaseShortcut" },
            { label: "Decrease font size", prop: "fontDecreaseShortcut" },
            { label: "Reset font size", prop: "fontResetShortcut" }
        ]},
        { heading: "Reset", hint: "Click a button, then press a key or combination. Esc cancels.", items: [
            { label: "Reset pane", prop: "resetPaneShortcut" },
            { label: "Reset all panes", prop: "resetAllShortcut" }
        ]}
    ]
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

    function shortcutValueFor(prop) {
        if (prop === "toggleShortcut") return settings.toggleShortcut;
        if (prop === "focusLeftShortcut") return settings.focusLeftShortcut;
        if (prop === "focusRightShortcut") return settings.focusRightShortcut;
        if (prop === "focusUpShortcut") return settings.focusUpShortcut;
        if (prop === "focusDownShortcut") return settings.focusDownShortcut;
        if (prop === "tabLeftShortcut") return settings.tabLeftShortcut;
        if (prop === "tabRightShortcut") return settings.tabRightShortcut;
        if (prop === "newTabShortcut") return settings.newTabShortcut;
        if (prop === "closeTabShortcut") return settings.closeTabShortcut;
        if (prop === "tabPageUpShortcut") return settings.tabPageUpShortcut;
        if (prop === "tabPageDownShortcut") return settings.tabPageDownShortcut;
        if (prop === "copyShortcut") return settings.copyShortcut;
        if (prop === "pasteShortcut") return settings.pasteShortcut;
        if (prop === "pasteInsertShortcut") return settings.pasteInsertShortcut;
        if (prop === "copyInsertShortcut") return settings.copyInsertShortcut;
        if (prop === "newTabShiftShortcut") return settings.newTabShiftShortcut;
        if (prop === "closePaneShortcut") return settings.closePaneShortcut;
        if (prop === "splitVerticalShortcut") return settings.splitVerticalShortcut;
        if (prop === "splitHorizontalShortcut") return settings.splitHorizontalShortcut;
        if (prop === "nextPaneShortcut") return settings.nextPaneShortcut;
        if (prop === "previousPaneShortcut") return settings.previousPaneShortcut;
        if (prop === "resizeLeftShortcut") return settings.resizeLeftShortcut;
        if (prop === "resizeRightShortcut") return settings.resizeRightShortcut;
        if (prop === "resizeUpShortcut") return settings.resizeUpShortcut;
        if (prop === "resizeDownShortcut") return settings.resizeDownShortcut;
        if (prop === "fontIncreaseShortcut") return settings.fontIncreaseShortcut;
        if (prop === "fontDecreaseShortcut") return settings.fontDecreaseShortcut;
        if (prop === "fontResetShortcut") return settings.fontResetShortcut;
        if (prop === "resetPaneShortcut") return settings.resetPaneShortcut;
        if (prop === "resetAllShortcut") return settings.resetAllShortcut;
        return "";
    }

    function setShortcutFor(prop, value) {
        if (prop === "toggleShortcut") settings.toggleShortcut = value;
        else if (prop === "focusLeftShortcut") settings.focusLeftShortcut = value;
        else if (prop === "focusRightShortcut") settings.focusRightShortcut = value;
        else if (prop === "focusUpShortcut") settings.focusUpShortcut = value;
        else if (prop === "focusDownShortcut") settings.focusDownShortcut = value;
        else if (prop === "tabLeftShortcut") settings.tabLeftShortcut = value;
        else if (prop === "tabRightShortcut") settings.tabRightShortcut = value;
        else if (prop === "newTabShortcut") settings.newTabShortcut = value;
        else if (prop === "closeTabShortcut") settings.closeTabShortcut = value;
        else if (prop === "tabPageUpShortcut") settings.tabPageUpShortcut = value;
        else if (prop === "tabPageDownShortcut") settings.tabPageDownShortcut = value;
        else if (prop === "copyShortcut") settings.copyShortcut = value;
        else if (prop === "pasteShortcut") settings.pasteShortcut = value;
        else if (prop === "pasteInsertShortcut") settings.pasteInsertShortcut = value;
        else if (prop === "copyInsertShortcut") settings.copyInsertShortcut = value;
        else if (prop === "newTabShiftShortcut") settings.newTabShiftShortcut = value;
        else if (prop === "closePaneShortcut") settings.closePaneShortcut = value;
        else if (prop === "splitVerticalShortcut") settings.splitVerticalShortcut = value;
        else if (prop === "splitHorizontalShortcut") settings.splitHorizontalShortcut = value;
        else if (prop === "nextPaneShortcut") settings.nextPaneShortcut = value;
        else if (prop === "previousPaneShortcut") settings.previousPaneShortcut = value;
        else if (prop === "resizeLeftShortcut") settings.resizeLeftShortcut = value;
        else if (prop === "resizeRightShortcut") settings.resizeRightShortcut = value;
        else if (prop === "resizeUpShortcut") settings.resizeUpShortcut = value;
        else if (prop === "resizeDownShortcut") settings.resizeDownShortcut = value;
        else if (prop === "fontIncreaseShortcut") settings.fontIncreaseShortcut = value;
        else if (prop === "fontDecreaseShortcut") settings.fontDecreaseShortcut = value;
        else if (prop === "fontResetShortcut") settings.fontResetShortcut = value;
        else if (prop === "resetPaneShortcut") settings.resetPaneShortcut = value;
        else if (prop === "resetAllShortcut") settings.resetAllShortcut = value;
    }

    function beginCapture(prop, button) {
        page.capturingShortcut = true;
        page.capturingProperty = prop;
        page.captureHint = "";
        if (button)
            button.forceActiveFocus();
    }

    function cancelCapture() {
        page.capturingShortcut = false;
        page.capturingProperty = "";
        page.captureHint = "";
    }

    function handleCapture(event, prop) {
        if (!page.capturingShortcut || page.capturingProperty !== prop)
            return;
        if (event.key === Qt.Key_Escape) {
            page.cancelCapture();
            event.accepted = true;
            return;
        }
        page.captureHint = settings.shortcutPreview(event.modifiers);
        const name = settings.shortcutFromKey(event.key, event.modifiers);
        if (name === "") {
            event.accepted = true;
            return;
        }
        page.setShortcutFor(prop, name);
        page.cancelCapture();
        event.accepted = true;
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
                cancelCapture();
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

    function pickerColor() {
        if (page.pickerTarget === "foreground")
            return settings.foreground;
        if (page.pickerTarget === "windowBorder")
            return settings.windowBorderColor;
        return settings.background;
    }

    function setPickerColor(color) {
        if (page.pickerTarget === "foreground")
            settings.foreground = color;
        else if (page.pickerTarget === "windowBorder")
            settings.windowBorderColor = color;
        else
            settings.background = color;
    }

    function syncPickerFromSettings() {
        const hsv = rgbToHsv(pickerColor());
        syncingPicker = true;
        pickHue = hsv.h;
        pickSat = hsv.s;
        pickVal = hsv.v;
        syncingPicker = false;
        if (hexField)
            hexField.text = colorHex(pickerColor());
    }

    function applyPickerColor() {
        if (syncingPicker)
            return;
        syncingPicker = true;
        setPickerColor(hsvToColor(pickHue, pickSat, pickVal));
        syncingPicker = false;
        if (hexField)
            hexField.text = colorHex(pickerColor());
    }

    function applyHexColor(text) {
        const value = text.trim();
        if (!/^#[0-9a-fA-F]{6}$/.test(value)) {
            hexField.text = colorHex(pickerColor());
            return;
        }
        setPickerColor(value);
        syncPickerFromSettings();
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        RowLayout {
            Layout.preferredHeight: 40
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            spacing: 10

            Text {
                text: "Settings"
                color: "#c0caf5"
                font.pixelSize: 16
                font.bold: true
                verticalAlignment: Text.AlignVCenter
            }
            Item { Layout.fillWidth: true }
            Button {
                text: "Close"
                Layout.preferredWidth: 120
                Layout.minimumHeight: 34
                onClicked: if (onClose) onClose()
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            color: "transparent"
            border.width: 0

            Row {
                id: tabRow
                anchors.fill: parent
                spacing: 0
                Repeater {
                    id: tabRepeater
                    model: page.tabNames
                    delegate: Rectangle {
                        required property int index
                        required property string modelData
                        width: parent.width / 6
                        height: parent.height
                        radius: 4
                        color: page.currentTab === index ? "#313244" : "transparent"
                        border.width: 0
                        Text {
                            anchors.centerIn: parent
                            text: modelData
                            color: page.currentTab === index ? "#7aa2f7" : "#c0caf5"
                            font.pixelSize: 12
                            font.bold: page.currentTab === index
                        }
                        Rectangle {
                            anchors.bottom: parent.bottom
                            anchors.horizontalCenter: parent.horizontalCenter
                            width: 36
                            height: 2
                            visible: page.currentTab === index
                            color: "#7aa2f7"
                        }
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: page.currentTab = index
                        }
                    }
                }
            }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: page.currentTab

            // General
            Flickable {
                id: generalFlick
                Layout.fillWidth: true
                Layout.fillHeight: true
                contentWidth: width
                contentHeight: generalForm.implicitHeight + 32
                clip: true
                boundsBehavior: Flickable.StopAtBounds

                ScrollBar.vertical: ScrollBar {
                    policy: generalFlick.contentHeight > generalFlick.height ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
                }

                ColumnLayout {
                    id: generalForm
                    x: 16
                    y: 16
                    width: parent.width - 32
                    spacing: 14

                    Text {
                        text: "General"
                        color: "#c0caf5"
                        font.pixelSize: 14
                        font.bold: true
                        Layout.fillWidth: true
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
                            id: toggleShortcutButton
                            Layout.fillWidth: true
                            Layout.minimumHeight: 34
                            text: {
                                if (page.capturingShortcut && page.capturingProperty === "toggleShortcut")
                                    return page.captureHint !== "" ? page.captureHint : "Press a shortcut…"
                                return page.shortcutValueFor("toggleShortcut")
                            }
                            focus: page.capturingShortcut && page.capturingProperty === "toggleShortcut"
                            onClicked: page.beginCapture("toggleShortcut", toggleShortcutButton)
                            Keys.onPressed: (event) => page.handleCapture(event, "toggleShortcut")
                            Keys.onReleased: (event) => {
                                if (page.capturingShortcut && page.capturingProperty === "toggleShortcut") {
                                    page.captureHint = settings.shortcutPreview(event.modifiers)
                                    event.accepted = true
                                }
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
                            text: "Logging"
                            color: "#c0caf5"
                            Layout.preferredWidth: page.labelWidth
                            horizontalAlignment: Text.AlignRight
                            verticalAlignment: Text.AlignVCenter
                        }
                        CheckBox {
                            text: "Enable debug logging"
                            checked: settings.logging
                            Layout.preferredWidth: 200
                            Layout.minimumHeight: 34
                            onClicked: settings.logging = checked
                        }
                    }

                    Text {
                        text: "Changes apply immediately and are saved."
                        color: "#565f89"
                        font.pixelSize: 11
                        Layout.fillWidth: true
                        Layout.leftMargin: page.labelWidth + 10
                        wrapMode: Text.Wrap
                    }
                }
            }

            // Terminal
            Flickable {
                id: terminalFlick
                Layout.fillWidth: true
                Layout.fillHeight: true
                contentWidth: width
                contentHeight: terminalForm.implicitHeight + 32
                clip: true
                boundsBehavior: Flickable.StopAtBounds

                ScrollBar.vertical: ScrollBar {
                    policy: terminalFlick.contentHeight > terminalFlick.height ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
                }

                ColumnLayout {
                    id: terminalForm
                    x: 16
                    y: 16
                    width: parent.width - 32
                    spacing: 14

                    Text {
                        text: "Terminal"
                        color: "#c0caf5"
                        font.pixelSize: 14
                        font.bold: true
                        Layout.fillWidth: true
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
                }
            }

            // Appearance
            Flickable {
                id: appearanceFlick
                Layout.fillWidth: true
                Layout.fillHeight: true
                contentWidth: width
                contentHeight: appearanceForm.implicitHeight + 32
                clip: true
                boundsBehavior: Flickable.StopAtBounds

                ScrollBar.vertical: ScrollBar {
                    policy: appearanceFlick.contentHeight > appearanceFlick.height ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
                }

                ColumnLayout {
                    id: appearanceForm
                    x: 16
                    y: 16
                    width: parent.width - 32
                    spacing: 14

                    Text {
                        text: "Appearance"
                        color: "#c0caf5"
                        font.pixelSize: 14
                        font.bold: true
                        Layout.fillWidth: true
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
                            id: backgroundSwatch
                            Layout.preferredWidth: 34
                            Layout.preferredHeight: 34
                            radius: 4
                            color: settings.background
                            border.color: page.pickingColor && page.pickerTarget === "background" ? "#7aa2f7" : "#c0caf5"
                            border.width: 1
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    page.pickerTarget = "background";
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
                                    if (page.pickingColor && page.pickerTarget === "background")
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
                                    if (page.pickingColor && page.pickerTarget === "background")
                                        page.syncPickerFromSettings();
                                }
                            }
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.leftMargin: page.labelWidth + 10
                        spacing: 8
                        visible: page.pickingColor && ((page.pickerTarget === "background" && settings.backgroundMode === "color") || page.pickerTarget === "foreground" || page.pickerTarget === "windowBorder")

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
                                text: page.colorHex(pickerColor())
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
                                color: page.pickerColor()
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

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Text {
                            text: "Foreground"
                            color: "#c0caf5"
                            Layout.preferredWidth: page.labelWidth
                            horizontalAlignment: Text.AlignRight
                            verticalAlignment: Text.AlignVCenter
                        }
                        Rectangle {
                            id: foregroundSwatch
                            Layout.preferredWidth: 34
                            Layout.preferredHeight: 34
                            radius: 4
                            color: settings.foreground
                            border.color: page.pickingColor && page.pickerTarget === "foreground" ? "#7aa2f7" : "#c0caf5"
                            border.width: 1
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    page.pickerTarget = "foreground";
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
                            color: "#ffffff"
                            border.color: settings.foreground === "#ffffff" ? "#c0caf5" : "#313244"
                            border.width: 1
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    settings.foreground = "#ffffff";
                                    if (page.pickingColor && page.pickerTarget === "foreground")
                                        page.syncPickerFromSettings();
                                }
                            }
                        }
                        Rectangle {
                            Layout.preferredWidth: 34
                            Layout.preferredHeight: 34
                            radius: 4
                            color: "#c0caf5"
                            border.color: settings.foreground === "#c0caf5" ? "#c0caf5" : "#313244"
                            border.width: 1
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    settings.foreground = "#c0caf5";
                                    if (page.pickingColor && page.pickerTarget === "foreground")
                                        page.syncPickerFromSettings();
                                }
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Text {
                            text: "Window border"
                            color: "#c0caf5"
                            Layout.preferredWidth: page.labelWidth
                            horizontalAlignment: Text.AlignRight
                            verticalAlignment: Text.AlignVCenter
                        }
                        CheckBox {
                            text: "Enabled"
                            checked: settings.windowBorderEnabled
                            Layout.preferredWidth: 120
                            Layout.minimumHeight: 34
                            onClicked: settings.windowBorderEnabled = checked
                        }
                        SpinBox {
                            Layout.preferredWidth: 80
                            Layout.minimumHeight: 34
                            from: 0
                            to: 8
                            stepSize: 1
                            value: settings.windowBorderWidth
                            onValueModified: settings.windowBorderWidth = value
                        }
                        Rectangle {
                            id: windowBorderSwatch
                            Layout.preferredWidth: 34
                            Layout.preferredHeight: 34
                            radius: 4
                            color: settings.windowBorderColor
                            border.color: page.pickingColor && page.pickerTarget === "windowBorder" ? "#7aa2f7" : "#c0caf5"
                            border.width: 1
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    page.pickerTarget = "windowBorder";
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
                            color: "#313244"
                            border.color: settings.windowBorderColor === "#313244" ? "#c0caf5" : "#313244"
                            border.width: 1
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    settings.windowBorderColor = "#313244";
                                    if (page.pickingColor && page.pickerTarget === "windowBorder")
                                        page.syncPickerFromSettings();
                                }
                            }
                        }
                        Rectangle {
                            Layout.preferredWidth: 34
                            Layout.preferredHeight: 34
                            radius: 4
                            color: "#7aa2f7"
                            border.color: settings.windowBorderColor === "#7aa2f7" ? "#c0caf5" : "#313244"
                            border.width: 1
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    settings.windowBorderColor = "#7aa2f7";
                                    if (page.pickingColor && page.pickerTarget === "windowBorder")
                                        page.syncPickerFromSettings();
                                }
                            }
                        }
                    }

                    Text {
                        text: "Border drawn around the drawer window. Width 0 hides it even when enabled."
                        color: "#565f89"
                        font.pixelSize: 11
                        Layout.fillWidth: true
                        Layout.leftMargin: page.labelWidth + 10
                        wrapMode: Text.Wrap
                    }
                }
            }

            // Drawer
            Flickable {
                id: drawerFlick
                Layout.fillWidth: true
                Layout.fillHeight: true
                contentWidth: width
                contentHeight: drawerForm.implicitHeight + 32
                clip: true
                boundsBehavior: Flickable.StopAtBounds

                ScrollBar.vertical: ScrollBar {
                    policy: drawerFlick.contentHeight > drawerFlick.height ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
                }

                ColumnLayout {
                    id: drawerForm
                    x: 16
                    y: 16
                    width: parent.width - 32
                    spacing: 14

                    Text {
                        text: "Drawer"
                        color: "#c0caf5"
                        font.pixelSize: 14
                        font.bold: true
                        Layout.fillWidth: true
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
                }
            }

            // Shortcuts
            Flickable {
                id: shortcutsFlick
                Layout.fillWidth: true
                Layout.fillHeight: true
                contentWidth: width
                contentHeight: shortcutsForm.implicitHeight + 32
                clip: true
                boundsBehavior: Flickable.StopAtBounds

                ScrollBar.vertical: ScrollBar {
                    policy: shortcutsFlick.contentHeight > shortcutsFlick.height ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
                }

                ColumnLayout {
                    id: shortcutsForm
                    x: 16
                    y: 16
                    width: parent.width - 32
                    spacing: 14

                    Text {
                        text: "Shortcuts"
                        color: "#c0caf5"
                        font.pixelSize: 14
                        font.bold: true
                        Layout.fillWidth: true
                    }

                    Text {
                        text: "Focus panes. Click a button, then press a key or combination. Esc cancels."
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
                            text: "Focus left"
                            color: "#c0caf5"
                            Layout.preferredWidth: page.labelWidth
                            horizontalAlignment: Text.AlignRight
                            verticalAlignment: Text.AlignVCenter
                        }
                        Button {
                            id: focusLeftButton
                            Layout.fillWidth: true
                            Layout.minimumHeight: 34
                            text: {
                                if (page.capturingShortcut && page.capturingProperty === "focusLeftShortcut")
                                    return page.captureHint !== "" ? page.captureHint : "Press a shortcut…"
                                return page.shortcutValueFor("focusLeftShortcut")
                            }
                            focus: page.capturingShortcut && page.capturingProperty === "focusLeftShortcut"
                            onClicked: page.beginCapture("focusLeftShortcut", focusLeftButton)
                            Keys.onPressed: (event) => page.handleCapture(event, "focusLeftShortcut")
                            Keys.onReleased: (event) => {
                                if (page.capturingShortcut && page.capturingProperty === "focusLeftShortcut") {
                                    page.captureHint = settings.shortcutPreview(event.modifiers)
                                    event.accepted = true
                                }
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Text {
                            text: "Focus right"
                            color: "#c0caf5"
                            Layout.preferredWidth: page.labelWidth
                            horizontalAlignment: Text.AlignRight
                            verticalAlignment: Text.AlignVCenter
                        }
                        Button {
                            id: focusRightButton
                            Layout.fillWidth: true
                            Layout.minimumHeight: 34
                            text: {
                                if (page.capturingShortcut && page.capturingProperty === "focusRightShortcut")
                                    return page.captureHint !== "" ? page.captureHint : "Press a shortcut…"
                                return page.shortcutValueFor("focusRightShortcut")
                            }
                            focus: page.capturingShortcut && page.capturingProperty === "focusRightShortcut"
                            onClicked: page.beginCapture("focusRightShortcut", focusRightButton)
                            Keys.onPressed: (event) => page.handleCapture(event, "focusRightShortcut")
                            Keys.onReleased: (event) => {
                                if (page.capturingShortcut && page.capturingProperty === "focusRightShortcut") {
                                    page.captureHint = settings.shortcutPreview(event.modifiers)
                                    event.accepted = true
                                }
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Text {
                            text: "Focus up"
                            color: "#c0caf5"
                            Layout.preferredWidth: page.labelWidth
                            horizontalAlignment: Text.AlignRight
                            verticalAlignment: Text.AlignVCenter
                        }
                        Button {
                            id: focusUpButton
                            Layout.fillWidth: true
                            Layout.minimumHeight: 34
                            text: {
                                if (page.capturingShortcut && page.capturingProperty === "focusUpShortcut")
                                    return page.captureHint !== "" ? page.captureHint : "Press a shortcut…"
                                return page.shortcutValueFor("focusUpShortcut")
                            }
                            focus: page.capturingShortcut && page.capturingProperty === "focusUpShortcut"
                            onClicked: page.beginCapture("focusUpShortcut", focusUpButton)
                            Keys.onPressed: (event) => page.handleCapture(event, "focusUpShortcut")
                            Keys.onReleased: (event) => {
                                if (page.capturingShortcut && page.capturingProperty === "focusUpShortcut") {
                                    page.captureHint = settings.shortcutPreview(event.modifiers)
                                    event.accepted = true
                                }
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Text {
                            text: "Focus down"
                            color: "#c0caf5"
                            Layout.preferredWidth: page.labelWidth
                            horizontalAlignment: Text.AlignRight
                            verticalAlignment: Text.AlignVCenter
                        }
                        Button {
                            id: focusDownButton
                            Layout.fillWidth: true
                            Layout.minimumHeight: 34
                            text: {
                                if (page.capturingShortcut && page.capturingProperty === "focusDownShortcut")
                                    return page.captureHint !== "" ? page.captureHint : "Press a shortcut…"
                                return page.shortcutValueFor("focusDownShortcut")
                            }
                            focus: page.capturingShortcut && page.capturingProperty === "focusDownShortcut"
                            onClicked: page.beginCapture("focusDownShortcut", focusDownButton)
                            Keys.onPressed: (event) => page.handleCapture(event, "focusDownShortcut")
                            Keys.onReleased: (event) => {
                                if (page.capturingShortcut && page.capturingProperty === "focusDownShortcut") {
                                    page.captureHint = settings.shortcutPreview(event.modifiers)
                                    event.accepted = true
                                }
                            }
                        }
                    }

                    Text {
                        text: "Tabs. Click a button, then press a key or combination. Esc cancels."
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
                            text: "Previous tab"
                            color: "#c0caf5"
                            Layout.preferredWidth: page.labelWidth
                            horizontalAlignment: Text.AlignRight
                            verticalAlignment: Text.AlignVCenter
                        }
                        Button {
                            id: tabLeftButton
                            Layout.fillWidth: true
                            Layout.minimumHeight: 34
                            text: {
                                if (page.capturingShortcut && page.capturingProperty === "tabLeftShortcut")
                                    return page.captureHint !== "" ? page.captureHint : "Press a shortcut…"
                                return page.shortcutValueFor("tabLeftShortcut")
                            }
                            focus: page.capturingShortcut && page.capturingProperty === "tabLeftShortcut"
                            onClicked: page.beginCapture("tabLeftShortcut", tabLeftButton)
                            Keys.onPressed: (event) => page.handleCapture(event, "tabLeftShortcut")
                            Keys.onReleased: (event) => {
                                if (page.capturingShortcut && page.capturingProperty === "tabLeftShortcut") {
                                    page.captureHint = settings.shortcutPreview(event.modifiers)
                                    event.accepted = true
                                }
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Text {
                            text: "Next tab"
                            color: "#c0caf5"
                            Layout.preferredWidth: page.labelWidth
                            horizontalAlignment: Text.AlignRight
                            verticalAlignment: Text.AlignVCenter
                        }
                        Button {
                            id: tabRightButton
                            Layout.fillWidth: true
                            Layout.minimumHeight: 34
                            text: {
                                if (page.capturingShortcut && page.capturingProperty === "tabRightShortcut")
                                    return page.captureHint !== "" ? page.captureHint : "Press a shortcut…"
                                return page.shortcutValueFor("tabRightShortcut")
                            }
                            focus: page.capturingShortcut && page.capturingProperty === "tabRightShortcut"
                            onClicked: page.beginCapture("tabRightShortcut", tabRightButton)
                            Keys.onPressed: (event) => page.handleCapture(event, "tabRightShortcut")
                            Keys.onReleased: (event) => {
                                if (page.capturingShortcut && page.capturingProperty === "tabRightShortcut") {
                                    page.captureHint = settings.shortcutPreview(event.modifiers)
                                    event.accepted = true
                                }
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Text {
                            text: "New tab"
                            color: "#c0caf5"
                            Layout.preferredWidth: page.labelWidth
                            horizontalAlignment: Text.AlignRight
                            verticalAlignment: Text.AlignVCenter
                        }
                        Button {
                            id: newTabButton
                            Layout.fillWidth: true
                            Layout.minimumHeight: 34
                            text: {
                                if (page.capturingShortcut && page.capturingProperty === "newTabShortcut")
                                    return page.captureHint !== "" ? page.captureHint : "Press a shortcut…"
                                return page.shortcutValueFor("newTabShortcut")
                            }
                            focus: page.capturingShortcut && page.capturingProperty === "newTabShortcut"
                            onClicked: page.beginCapture("newTabShortcut", newTabButton)
                            Keys.onPressed: (event) => page.handleCapture(event, "newTabShortcut")
                            Keys.onReleased: (event) => {
                                if (page.capturingShortcut && page.capturingProperty === "newTabShortcut") {
                                    page.captureHint = settings.shortcutPreview(event.modifiers)
                                    event.accepted = true
                                }
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Text {
                            text: "Close tab"
                            color: "#c0caf5"
                            Layout.preferredWidth: page.labelWidth
                            horizontalAlignment: Text.AlignRight
                            verticalAlignment: Text.AlignVCenter
                        }
                        Button {
                            id: closeTabButton
                            Layout.fillWidth: true
                            Layout.minimumHeight: 34
                            text: {
                                if (page.capturingShortcut && page.capturingProperty === "closeTabShortcut")
                                    return page.captureHint !== "" ? page.captureHint : "Press a shortcut…"
                                return page.shortcutValueFor("closeTabShortcut")
                            }
                            focus: page.capturingShortcut && page.capturingProperty === "closeTabShortcut"
                            onClicked: page.beginCapture("closeTabShortcut", closeTabButton)
                            Keys.onPressed: (event) => page.handleCapture(event, "closeTabShortcut")
                            Keys.onReleased: (event) => {
                                if (page.capturingShortcut && page.capturingProperty === "closeTabShortcut") {
                                    page.captureHint = settings.shortcutPreview(event.modifiers)
                                    event.accepted = true
                                }
                            }
                        }
                    }

                    Repeater {
                        model: page.shortcutGroups
                        delegate: ColumnLayout {
                            required property var modelData
                            property var group: modelData
                            Layout.fillWidth: true
                            spacing: 14

                            Text {
                                text: group.heading
                                color: "#7aa2f7"
                                font.pixelSize: 12
                                font.bold: true
                                Layout.fillWidth: true
                            }
                            Text {
                                text: group.hint
                                color: "#565f89"
                                font.pixelSize: 11
                                Layout.fillWidth: true
                                Layout.leftMargin: page.labelWidth + 10
                                wrapMode: Text.Wrap
                            }
                            Repeater {
                                model: group.items
                                delegate: RowLayout {
                                    required property var modelData
                                    Layout.fillWidth: true
                                    spacing: 10

                                    Text {
                                        text: modelData.label
                                        color: "#c0caf5"
                                        Layout.preferredWidth: page.labelWidth
                                        horizontalAlignment: Text.AlignRight
                                        verticalAlignment: Text.AlignVCenter
                                    }
                                    Button {
                                        id: captureButton
                                        Layout.fillWidth: true
                                        Layout.minimumHeight: 34
                                        text: {
                                            if (page.capturingShortcut && page.capturingProperty === modelData.prop)
                                                return page.captureHint !== "" ? page.captureHint : "Press a shortcut…"
                                            return page.shortcutValueFor(modelData.prop)
                                        }
                                        focus: page.capturingShortcut && page.capturingProperty === modelData.prop
                                        onClicked: page.beginCapture(modelData.prop, captureButton)
                                        Keys.onPressed: (event) => page.handleCapture(event, modelData.prop)
                                        Keys.onReleased: (event) => {
                                            if (page.capturingShortcut && page.capturingProperty === modelData.prop) {
                                                page.captureHint = settings.shortcutPreview(event.modifiers)
                                                event.accepted = true
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // Panes
            Flickable {
                id: panesFlick
                Layout.fillWidth: true
                Layout.fillHeight: true
                contentWidth: width
                contentHeight: panesForm.implicitHeight + 32
                clip: true
                boundsBehavior: Flickable.StopAtBounds

                ScrollBar.vertical: ScrollBar {
                    policy: panesFlick.contentHeight > panesFlick.height ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
                }

                ColumnLayout {
                    id: panesForm
                    x: 16
                    y: 16
                    width: parent.width - 32
                    spacing: 14

                    Text {
                        text: "Panes"
                        color: "#c0caf5"
                        font.pixelSize: 14
                        font.bold: true
                        Layout.fillWidth: true
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Text {
                            text: "Wrap at edge"
                            color: "#c0caf5"
                            Layout.preferredWidth: page.labelWidth
                            horizontalAlignment: Text.AlignRight
                            verticalAlignment: Text.AlignVCenter
                        }
                        CheckBox {
                            text: "Wrap to the first pane at the edge"
                            checked: settings.paneFocusWrap
                            Layout.preferredWidth: 300
                            Layout.minimumHeight: 34
                            onClicked: settings.paneFocusWrap = checked
                        }
                    }

                    Text {
                        text: "When off, moving past the leftmost, rightmost, topmost or bottommost pane is a no-op. When on, focus wraps to the opposite extreme in that direction."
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
                            text: "Divider double-click"
                            color: "#c0caf5"
                            Layout.preferredWidth: page.labelWidth
                            horizontalAlignment: Text.AlignRight
                            verticalAlignment: Text.AlignVCenter
                        }
                        CheckBox {
                            text: "Auto-size the split on double-click"
                            checked: settings.dividerDoubleClickEnabled
                            Layout.preferredWidth: 300
                            Layout.minimumHeight: 34
                            onClicked: settings.dividerDoubleClickEnabled = checked
                        }
                    }

                    Text {
                        text: "Double-clicking a divider expands the pane holding the focus to the maximum (85/15) or collapses back to 50/50 when already expanded. Single drags still resize the split."
                        color: "#565f89"
                        font.pixelSize: 11
                        Layout.fillWidth: true
                        Layout.leftMargin: page.labelWidth + 10
                        wrapMode: Text.Wrap
                    }
                }
            }
        }
    }

    Component.onCompleted: applyHistory()
}
