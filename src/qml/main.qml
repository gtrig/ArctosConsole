import QtQuick
import QtQuick.Window
import QtQuick.Layouts
import ArctosConsole 1.0

Window {
    id: root
    width: controls.overlayMode ? Math.max(1, controls.screenWidth) : targetWidth
    height: controls.overlayMode ? Math.max(1, controls.screenHeight) : targetHeight
    property int screenW: controls.screenWidth > 0 ? controls.screenWidth : Screen.width
    property int screenH: controls.screenHeight > 0 ? controls.screenHeight : Screen.height
    property int settingsRevision: 0
    property int targetHeight: {
        settingsRevision;
        return settings.resolvedHeight(screenH);
    }
    property int targetWidth: {
        settingsRevision;
        return settings.resolvedWidth(screenW);
    }
    property real slideY: -targetHeight
    property int renamingIndex: -1
    property string renameDraft: ""
    visible: false
    color: controls.overlayMode ? "transparent"
        : (settings.backgroundMode === "image" ? "#000000" : settings.background)
    title: "ArctosConsole"
    opacity: 1
    flags: Qt.Window | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint

    function updateMask() {
        if (!controls.overlayMode)
            return;
        controls.setInputRect(drawer.x, drawer.y, drawer.width, drawer.height);
    }

    function openDrawer() {
        controls.prepareShow();
        slideAnim.stop();
        slideY = -targetHeight;
        root.visible = true;
        updateMask();
        slideAnim.to = 0;
        slideAnim.start();
        focusCurrentTerminal();
    }

    function closeDrawer() {
        slideAnim.stop();
        slideAnim.to = -targetHeight;
        slideAnim.start();
    }

    function focusCurrentTerminal() {
        if (controls.settingsOpen || renamingIndex >= 0)
            return;
        const pane = terminalViews.itemAt(sessions.currentIndex);
        if (pane && pane.termView)
            pane.termView.forceActiveFocus();
    }

    function beginRename(index, title) {
        renamingIndex = index;
        renameDraft = title || "";
    }

    function commitRename() {
        if (renamingIndex < 0)
            return;
        sessions.renameSession(renamingIndex, renameDraft);
        renamingIndex = -1;
        renameDraft = "";
        focusCurrentTerminal();
    }

    function cancelRename() {
        renamingIndex = -1;
        renameDraft = "";
        focusCurrentTerminal();
    }

    Item {
        id: drawer
        width: root.targetWidth
        height: root.targetHeight
        x: Math.round((root.width - width) / 2)
        y: root.slideY
        clip: true

        onXChanged: root.updateMask()
        onYChanged: root.updateMask()
        onWidthChanged: root.updateMask()
        onHeightChanged: root.updateMask()

        Rectangle {
            anchors.fill: parent
            color: settings.background
            opacity: settings.backgroundOpacity / 100
            visible: settings.backgroundMode !== "image"
        }
        Image {
            anchors.fill: parent
            source: settings.backgroundImage === "" ? ""
                : settings.backgroundImage.startsWith("file:") ? settings.backgroundImage
                : "file://" + settings.backgroundImage
            fillMode: Image.PreserveAspectCrop
            visible: settings.backgroundMode === "image" && settings.backgroundImage !== ""
            opacity: settings.backgroundOpacity / 100
        }

        SessionManager { id: sessions }

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            StackLayout {
                id: terminalStack
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: sessions.currentIndex
                Repeater {
                    id: terminalViews
                    model: sessions.sessions
                    delegate: Item {
                        id: sessionPane
                        required property var modelData
                        property alias termView: term
                        width: parent ? parent.width : 0
                        height: parent ? parent.height : 0

                        TerminalView {
                            id: term
                            anchors.left: parent.left
                            anchors.top: parent.top
                            anchors.bottom: parent.bottom
                            width: Math.max(0, parent.width - 12)
                            bridge: modelData.bridge
                            background: settings.background
                            font: settings.font
                            focus: modelData.index === sessions.currentIndex && !controls.settingsOpen && root.renamingIndex < 0
                            Keys.onPressed: (event) => {
                                if (settings.shortcutMatches(event.key, event.modifiers, settings.toggleShortcut)) {
                                    controls.toggleDrawer();
                                    event.accepted = true;
                                    return;
                                }
                                const ctrlShift = (event.modifiers & Qt.ControlModifier) && (event.modifiers & Qt.ShiftModifier);
                                if (ctrlShift && event.key === Qt.Key_C) {
                                    term.copySelection();
                                    event.accepted = true;
                                    return;
                                }
                                if (ctrlShift && event.key === Qt.Key_V) {
                                    term.pasteClipboard();
                                    event.accepted = true;
                                    return;
                                }
                                if (ctrlShift && event.key === Qt.Key_T) {
                                    sessions.addSession();
                                    event.accepted = true;
                                    return;
                                }
                                if (ctrlShift && event.key === Qt.Key_W) {
                                    sessions.closeSession(sessions.currentIndex);
                                    event.accepted = true;
                                    return;
                                }
                                if ((event.modifiers & Qt.ShiftModifier) && event.key === Qt.Key_Insert) {
                                    term.pasteClipboard();
                                    event.accepted = true;
                                    return;
                                }
                                if ((event.modifiers & Qt.ControlModifier) && event.key === Qt.Key_Insert) {
                                    term.copySelection();
                                    event.accepted = true;
                                    return;
                                }
                                if (event.key !== Qt.Key_Shift && event.key !== Qt.Key_Control
                                        && event.key !== Qt.Key_Alt && event.key !== Qt.Key_Meta)
                                    term.clearSelection();
                                modelData.bridge.sendKey(event.key, event.modifiers, event.text);
                            }
                        }

                        Item {
                            id: scrollTrack
                            anchors.right: parent.right
                            anchors.top: parent.top
                            anchors.bottom: parent.bottom
                            width: 12
                            visible: modelData.bridge.totalLines > modelData.bridge.rows

                            readonly property int maxScroll: Math.max(0, modelData.bridge.totalLines - modelData.bridge.rows)
                            readonly property real thumbH: Math.max(24, height * modelData.bridge.rows / Math.max(1, modelData.bridge.totalLines))
                            readonly property real thumbY: maxScroll <= 0 ? height - thumbH
                                : (height - thumbH) * (1 - modelData.bridge.scrollOffset / maxScroll)

                            Rectangle {
                                anchors.fill: parent
                                color: "#16161e"
                            }
                            Rectangle {
                                x: 3
                                y: scrollTrack.thumbY
                                width: 6
                                height: scrollTrack.thumbH
                                radius: 3
                                color: scrollDrag.pressed || scrollDrag.containsMouse ? "#7aa2f7" : "#414868"
                            }
                            MouseArea {
                                id: scrollDrag
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                function apply(mouseY) {
                                    if (scrollTrack.maxScroll <= 0)
                                        return;
                                    const travel = Math.max(1, scrollTrack.height - scrollTrack.thumbH);
                                    const ratio = Math.max(0, Math.min(1, (mouseY - scrollTrack.thumbH / 2) / travel));
                                    modelData.bridge.scrollOffset = Math.round((1 - ratio) * scrollTrack.maxScroll);
                                }
                                onPressed: (mouse) => apply(mouse.y)
                                onPositionChanged: (mouse) => {
                                    if (pressed)
                                        apply(mouse.y);
                                }
                            }
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 6
                color: resizeBar.pressed || resizeBar.containsMouse ? "#7aa2f7" : "#24253a"
                MouseArea {
                    id: resizeBar
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.SizeVerCursor
                    property real startY: 0
                    property real startH: 0
                    onPressed: (mouse) => {
                        startY = mapToItem(drawer, mouse.x, mouse.y).y;
                        startH = drawer.height;
                    }
                    onPositionChanged: (mouse) => {
                        if (!pressed)
                            return;
                        const y = mapToItem(drawer, mouse.x, mouse.y).y;
                        settings.setDrawerPixelSize(drawer.width, Math.round(startH + (y - startY)), root.screenW, root.screenH);
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 8
                Layout.rightMargin: 8
                Layout.bottomMargin: 6
                Layout.preferredHeight: 40
                spacing: 6

                Repeater {
                    model: sessions.sessions
                    delegate: Rectangle {
                        id: tab
                        required property var modelData
                        width: root.renamingIndex === modelData.index ? 180 : 160
                        height: 28
                        radius: 4
                        color: modelData.index === sessions.currentIndex ? "#313244" : "#2a2b3c"

                        Text {
                            visible: root.renamingIndex !== modelData.index
                            anchors.left: parent.left
                            anchors.leftMargin: 8
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.right: closeTab.left
                            anchors.rightMargin: 6
                            elide: Text.ElideRight
                            text: modelData.title || ("Shell " + (modelData.index + 1))
                            color: modelData.index === sessions.currentIndex ? "#c0caf5" : "#a9b1d0"
                            font.pixelSize: 12
                        }
                        TextInput {
                            id: renameField
                            visible: root.renamingIndex === modelData.index
                            anchors.left: parent.left
                            anchors.leftMargin: 8
                            anchors.right: closeTab.left
                            anchors.rightMargin: 4
                            anchors.verticalCenter: parent.verticalCenter
                            color: "#c0caf5"
                            font.pixelSize: 12
                            clip: true
                            selectByMouse: true
                            text: root.renameDraft
                            onTextChanged: if (visible) root.renameDraft = text
                            Keys.onReturnPressed: root.commitRename()
                            Keys.onEnterPressed: root.commitRename()
                            Keys.onEscapePressed: root.cancelRename()
                            property bool renameArmed: false
                            onActiveFocusChanged: {
                                if (activeFocus)
                                    renameArmed = true;
                                else if (renameArmed && root.renamingIndex === modelData.index)
                                    root.commitRename();
                            }
                            onVisibleChanged: {
                                renameArmed = false;
                                if (visible) {
                                    forceActiveFocus();
                                    selectAll();
                                }
                            }
                        }
                        Rectangle {
                            id: closeTab
                            anchors.right: parent.right
                            anchors.rightMargin: 4
                            anchors.verticalCenter: parent.verticalCenter
                            width: 16
                            height: 16
                            radius: 3
                            color: closeArea.containsMouse ? "#414357" : "transparent"
                            Text {
                                anchors.centerIn: parent
                                text: "×"
                                color: "#c0caf5"
                                font.pixelSize: 12
                            }
                            MouseArea {
                                id: closeArea
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    if (root.renamingIndex === modelData.index)
                                        root.cancelRename();
                                    sessions.closeSession(modelData.index);
                                }
                            }
                        }
                        MouseArea {
                            anchors.fill: parent
                            anchors.rightMargin: 20
                            enabled: root.renamingIndex !== modelData.index
                            onClicked: sessions.currentIndex = modelData.index
                            onDoubleClicked: root.beginRename(modelData.index, modelData.title || ("Shell " + (modelData.index + 1)))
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

                Rectangle {
                    width: 52
                    height: 28
                    radius: 4
                    color: areaHide.pressed ? "#414357" : areaHide.containsMouse ? "#313244" : "transparent"
                    Text {
                        anchors.centerIn: parent
                        text: "Hide"
                        color: "#c0caf5"
                        font.pixelSize: 11
                    }
                    MouseArea {
                        id: areaHide
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: controls.hideDrawer()
                    }
                }
            }
        }

        Loader {
            id: settingsLoader
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 52
            anchors.right: parent.right
            width: Math.min(520, Math.max(360, parent.width * 0.46))
            active: controls.settingsOpen
            source: "qrc:/qml/settings.qml"
            z: 10
            onLoaded: {
                item.sessions = sessions;
                item.onClose = () => controls.closeSettings();
                item.width = Qt.binding(() => settingsLoader.width);
                item.height = Qt.binding(() => settingsLoader.height);
                item.forceActiveFocus();
            }
        }

        MouseArea {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: 6
            hoverEnabled: true
            cursorShape: Qt.SizeHorCursor
            property real startX: 0
            property real startW: 0
            onPressed: (mouse) => {
                startX = mapToItem(drawer, mouse.x, mouse.y).x;
                startW = drawer.width;
            }
            onPositionChanged: (mouse) => {
                if (!pressed)
                    return;
                const x = mapToItem(drawer, mouse.x, mouse.y).x;
                settings.setDrawerPixelSize(Math.round(startW - (x - startX) * 2), drawer.height, root.screenW, root.screenH);
            }
        }
        MouseArea {
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: 6
            enabled: !controls.settingsOpen
            hoverEnabled: true
            cursorShape: Qt.SizeHorCursor
            property real startX: 0
            property real startW: 0
            onPressed: (mouse) => {
                startX = mapToItem(drawer, mouse.x, mouse.y).x;
                startW = drawer.width;
            }
            onPositionChanged: (mouse) => {
                if (!pressed)
                    return;
                const x = mapToItem(drawer, mouse.x, mouse.y).x;
                settings.setDrawerPixelSize(Math.round(startW + (x - startX) * 2), drawer.height, root.screenW, root.screenH);
            }
        }
    }

    NumberAnimation {
        id: slideAnim
        target: root
        property: "slideY"
        duration: 180
        easing.type: Easing.OutCubic
        onFinished: {
            if (!controls.drawerOpen && root.slideY <= -root.targetHeight + 1)
                controls.finishHide();
            root.updateMask();
        }
    }

    Connections {
        target: settings
        function onSettingsChanged() { root.settingsRevision++ }
    }

    Connections {
        target: sessions
        function onCurrentChanged() { root.focusCurrentTerminal() }
    }

    Connections {
        target: controls
        function onStateChanged() {
            if (controls.drawerOpen) {
                if (!root.visible || root.slideY < 0)
                    root.openDrawer();
                else
                    root.focusCurrentTerminal();
            } else if (root.visible) {
                root.closeDrawer();
            }
        }
    }

    Shortcut {
        sequence: "Esc"
        enabled: controls.settingsOpen && !(settingsLoader.item && settingsLoader.item.capturingShortcut)
        onActivated: controls.closeSettings()
    }

    Component.onCompleted: {
        if (controls.drawerOpen)
            openDrawer();
    }
}
