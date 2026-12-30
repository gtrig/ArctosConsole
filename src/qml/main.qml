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
    property var termViews: ({})
    property bool menuOpen: false
    property int menuTab: -1
    property int menuPane: 0
    property bool menuHasSelection: false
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

    function registerTerm(id, view) {
        const next = root.termViews;
        next[id] = view;
        root.termViews = next;
    }

    function unregisterTerm(id, view) {
        if (root.termViews[id] === view) {
            const next = root.termViews;
            delete next[id];
            root.termViews = next;
        }
    }

    function focusCurrentTerminal() {
        if (controls.settingsOpen || renamingIndex >= 0 || menuOpen)
            return;
        Qt.callLater(() => {
            const pane = root.termViews[sessions.focusedPaneId];
            if (pane)
                pane.forceActiveFocus();
        });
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

    function tabTitle(index) {
        if (!sessions.tabs[index])
            return "Shell " + (index + 1);
        return sessions.tabs[index].title || ("Shell " + (index + 1));
    }

    function openContextMenu(tabIndex, paneId, x, y) {
        menuTab = tabIndex;
        menuPane = paneId;
        const view = root.termViews[paneId];
        menuHasSelection = !!(view && view.hasSelection);
        menuOpen = true;
        const menuW = contextMenu.width;
        const menuH = contextMenu.height;
        contextMenu.x = Math.max(8, Math.min(x, drawer.width - menuW - 8));
        contextMenu.y = Math.max(8, Math.min(y, drawer.height - menuH - 8));
    }

    function closeContextMenu() {
        if (!menuOpen)
            return;
        menuOpen = false;
        focusCurrentTerminal();
    }

    function runMenuAction(action) {
        const tabIndex = menuTab;
        const paneId = menuPane;
        const view = root.termViews[paneId];
        menuOpen = false;
        if (action === "newTab") {
            sessions.addSession();
        } else if (action === "renameTab") {
            sessions.currentIndex = tabIndex;
            beginRename(tabIndex, tabTitle(tabIndex));
            return;
        } else if (action === "closeTab") {
            sessions.closeSession(tabIndex);
        } else if (action === "copy") {
            if (view)
                view.copySelection();
        } else if (action === "paste") {
            if (view)
                view.pasteClipboard();
        } else if (action === "splitVertical") {
            sessions.splitPane(paneId, "vertical");
        } else if (action === "splitHorizontal") {
            sessions.splitPane(paneId, "horizontal");
        } else if (action === "closeWindow") {
            sessions.closePane(paneId);
        }
        focusCurrentTerminal();
    }

    function handleTerminalKey(term, bridge, event) {
        if (settings.shortcutMatches(event.key, event.modifiers, settings.toggleShortcut)) {
            controls.toggleDrawer();
            event.accepted = true;
            return;
        }
        // Configured focus shortcuts (default Alt+Arrow) move focus between
        // split windows. Intercept before the key reaches the pty so the
        // shell does not receive the escape sequence.
        if (settings.shortcutMatches(event.key, event.modifiers, settings.focusLeftShortcut)) {
            sessions.moveFocus("left", settings.paneFocusWrap);
            event.accepted = true;
            return;
        }
        if (settings.shortcutMatches(event.key, event.modifiers, settings.focusRightShortcut)) {
            sessions.moveFocus("right", settings.paneFocusWrap);
            event.accepted = true;
            return;
        }
        if (settings.shortcutMatches(event.key, event.modifiers, settings.focusUpShortcut)) {
            sessions.moveFocus("up", settings.paneFocusWrap);
            event.accepted = true;
            return;
        }
        if (settings.shortcutMatches(event.key, event.modifiers, settings.focusDownShortcut)) {
            sessions.moveFocus("down", settings.paneFocusWrap);
            event.accepted = true;
            return;
        }
        // Tab navigation / creation / closing (default Shift+Left/Right,
        // Ctrl+T / Ctrl+Shift+W). Ctrl+W closes the active pane (see
        // closePaneShortcut below). Intercept before the pty sees the
        // escape sequence or the Ctrl+T/W history/word-delete semantics.
        if (settings.shortcutMatches(event.key, event.modifiers, settings.tabLeftShortcut)) {
            sessions.moveTab("left");
            event.accepted = true;
            return;
        }
        if (settings.shortcutMatches(event.key, event.modifiers, settings.tabRightShortcut)) {
            sessions.moveTab("right");
            event.accepted = true;
            return;
        }
        if (settings.shortcutMatches(event.key, event.modifiers, settings.newTabShortcut)) {
            sessions.addSession();
            event.accepted = true;
            return;
        }
        if (settings.shortcutMatches(event.key, event.modifiers, settings.closeTabShortcut)) {
            sessions.closeSession(sessions.currentIndex);
            event.accepted = true;
            return;
        }
        // Font size (configurable, default Ctrl+Plus / Ctrl+Minus / Ctrl+0).
        // Intercept before the pty sees the key; reset returns to 14.
        if (settings.shortcutMatches(event.key, event.modifiers, settings.fontIncreaseShortcut)) {
            settings.fontPixelSize = Math.min(40, settings.fontPixelSize + 1);
            event.accepted = true;
            return;
        }
        if (settings.shortcutMatches(event.key, event.modifiers, settings.fontDecreaseShortcut)) {
            settings.fontPixelSize = Math.max(8, settings.fontPixelSize - 1);
            event.accepted = true;
            return;
        }
        if (settings.shortcutMatches(event.key, event.modifiers, settings.fontResetShortcut)) {
            settings.fontPixelSize = 14;
            event.accepted = true;
            return;
        }
        // Alternative tab navigation (configurable, default Ctrl+PageUp/Down).
        if (settings.shortcutMatches(event.key, event.modifiers, settings.tabPageUpShortcut)) {
            sessions.moveTab("left");
            event.accepted = true;
            return;
        }
        if (settings.shortcutMatches(event.key, event.modifiers, settings.tabPageDownShortcut)) {
            sessions.moveTab("right");
            event.accepted = true;
            return;
        }
        if (settings.shortcutMatches(event.key, event.modifiers, settings.copyShortcut)) {
            term.copySelection();
            event.accepted = true;
            return;
        }
        if (settings.shortcutMatches(event.key, event.modifiers, settings.pasteShortcut)) {
            term.pasteClipboard();
            event.accepted = true;
            return;
        }
        if (settings.shortcutMatches(event.key, event.modifiers, settings.newTabShiftShortcut)) {
            sessions.addSession();
            event.accepted = true;
            return;
        }
        if (settings.shortcutMatches(event.key, event.modifiers, settings.closePaneShortcut)) {
            sessions.closeFocusedPane();
            event.accepted = true;
            return;
        }
        if (settings.shortcutMatches(event.key, event.modifiers, settings.splitVerticalShortcut)) {
            sessions.splitFocused("vertical");
            event.accepted = true;
            return;
        }
        if (settings.shortcutMatches(event.key, event.modifiers, settings.nextPaneShortcut)) {
            sessions.cyclePane("next");
            event.accepted = true;
            return;
        }
        if (settings.shortcutMatches(event.key, event.modifiers, settings.previousPaneShortcut)) {
            sessions.cyclePane("previous");
            event.accepted = true;
            return;
        }
        if (settings.shortcutMatches(event.key, event.modifiers, settings.resetPaneShortcut)) {
            sessions.restartFocusedPane();
            event.accepted = true;
            return;
        }
        if (settings.shortcutMatches(event.key, event.modifiers, settings.resetAllShortcut)) {
            sessions.restartAll();
            event.accepted = true;
            return;
        }
        if (settings.shortcutMatches(event.key, event.modifiers, settings.resizeLeftShortcut)) {
            sessions.nudgeFocusedSplit("left");
            event.accepted = true;
            return;
        }
        if (settings.shortcutMatches(event.key, event.modifiers, settings.resizeRightShortcut)) {
            sessions.nudgeFocusedSplit("right");
            event.accepted = true;
            return;
        }
        if (settings.shortcutMatches(event.key, event.modifiers, settings.resizeUpShortcut)) {
            sessions.nudgeFocusedSplit("up");
            event.accepted = true;
            return;
        }
        if (settings.shortcutMatches(event.key, event.modifiers, settings.resizeDownShortcut)) {
            sessions.nudgeFocusedSplit("down");
            event.accepted = true;
            return;
        }
        if (settings.shortcutMatches(event.key, event.modifiers, settings.splitHorizontalShortcut)) {
            sessions.splitFocused("horizontal");
            event.accepted = true;
            return;
        }
        if (settings.shortcutMatches(event.key, event.modifiers, settings.pasteInsertShortcut)) {
            term.pasteClipboard();
            event.accepted = true;
            return;
        }
        if (settings.shortcutMatches(event.key, event.modifiers, settings.copyInsertShortcut)) {
            term.copySelection();
            event.accepted = true;
            return;
        }
        if (event.key !== Qt.Key_Shift && event.key !== Qt.Key_Control
                && event.key !== Qt.Key_Alt && event.key !== Qt.Key_Meta)
            term.clearSelection();
        bridge.sendKey(event.key, event.modifiers, event.text);
        event.accepted = true;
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

        BackgroundLayer {
            anchors.fill: parent
            mode: settings.backgroundMode
            fillColor: settings.background
            imagePath: settings.backgroundImage
            effect: settings.backgroundEffect
            strength: settings.backgroundEffectStrength
            backgroundOpacity: settings.backgroundOpacity
        }

        // Outer window border. Transparent fill so clicks pass through to
        // the content below; the border itself is drawn over the drawer
        // edge so it stays visible above the background and terminal area.
        Rectangle {
            anchors.fill: parent
            z: 3
            color: "transparent"
            border.color: settings.windowBorderColor
            border.width: settings.windowBorderEnabled ? settings.windowBorderWidth : 0
        }

        SessionManager { id: sessions }

    component PaneTree: Item {
        id: paneTree
        property var node: null
        property int tabIndex: 0
        property bool splitTab: false

        Loader {
            id: nodeLoader
            anchors.fill: parent
            active: paneTree.node !== null && paneTree.node !== undefined
            sourceComponent: paneTree.node && paneTree.node.type === "split" ? splitPaneComponent : leafPaneComponent
            function syncItem() {
                if (!item)
                    return;
                item.node = Qt.binding(() => paneTree.node);
                item.tabIndex = Qt.binding(() => paneTree.tabIndex);
                item.splitTab = Qt.binding(() => paneTree.splitTab);
            }
            onLoaded: syncItem()
        }
        onNodeChanged: nodeLoader.syncItem()
        onTabIndexChanged: nodeLoader.syncItem()
        onSplitTabChanged: nodeLoader.syncItem()
    }

    Component {
        id: splitPaneComponent
        SplitPane {}
    }

    Component {
        id: leafPaneComponent
        LeafPane {}
    }

    component SplitPane: Item {
        id: splitPane
        property var node
        property int tabIndex: 0
        property bool splitTab: true
        property bool dragging: false
        property bool dragMoved: false
        property real dragRatio: 0.5
        readonly property bool sideBySide: node && node.orientation === "vertical"
        readonly property real shownRatio: dragging ? dragRatio : (node ? node.ratio : 0.5)
        readonly property real handle: 6

        PaneTree {
            id: firstPane
            node: splitPane.node ? splitPane.node.first : null
            tabIndex: splitPane.tabIndex
            splitTab: true
            x: 0
            y: 0
            width: splitPane.sideBySide ? Math.max(0, (splitPane.width - splitPane.handle) * splitPane.shownRatio) : splitPane.width
            height: splitPane.sideBySide ? splitPane.height : Math.max(0, (splitPane.height - splitPane.handle) * splitPane.shownRatio)
        }
        Rectangle {
            id: splitHandle
            x: splitPane.sideBySide ? firstPane.width : 0
            y: splitPane.sideBySide ? 0 : firstPane.height
            width: splitPane.sideBySide ? splitPane.handle : splitPane.width
            height: splitPane.sideBySide ? splitPane.height : splitPane.handle
            color: splitDrag.pressed || splitDrag.containsMouse ? "#7aa2f7" : "#24253a"
            MouseArea {
                id: splitDrag
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: splitPane.sideBySide ? Qt.SizeHorCursor : Qt.SizeVerCursor
                onPressed: {
                    splitPane.dragging = true;
                    splitPane.dragMoved = false;
                    splitPane.dragRatio = splitPane.node ? splitPane.node.ratio : 0.5;
                }
                onPositionChanged: (mouse) => {
                    if (!pressed)
                        return;
                    splitPane.dragMoved = true;
                    const span = splitPane.sideBySide ? splitPane.width : splitPane.height;
                    const usable = Math.max(1, span - splitPane.handle);
                    const pos = splitPane.sideBySide
                        ? mapToItem(splitPane, mouse.x, mouse.y).x
                        : mapToItem(splitPane, mouse.x, mouse.y).y;
                    const minRatio = Math.min(0.45, 80 / usable);
                    splitPane.dragRatio = Math.max(minRatio, Math.min(1 - minRatio, pos / usable));
                }
                onReleased: {
                    // Only apply the drag if the pointer actually moved; a plain
                    // (double-)click must not overwrite the toggleSplitRatio call.
                    if (splitPane.dragMoved && splitPane.node)
                        sessions.setSplitRatio(splitPane.node.id, splitPane.dragRatio);
                    splitPane.dragging = false;
                    splitPane.dragMoved = false;
                }
                onCanceled: {
                    splitPane.dragging = false;
                    splitPane.dragMoved = false;
                }
                onDoubleClicked: {
                    // Double-click auto-sizes the split in the direction of
                    // the focused pane: expand it to the max, or collapse back
                    // to 50/50 when already expanded. Disabled via Settings.
                    if (settings.dividerDoubleClickEnabled && splitPane.node)
                        sessions.toggleSplitRatio(splitPane.node.id);
                }
            }
        }
        PaneTree {
            node: splitPane.node ? splitPane.node.second : null
            tabIndex: splitPane.tabIndex
            splitTab: true
            x: splitPane.sideBySide ? firstPane.width + splitPane.handle : 0
            y: splitPane.sideBySide ? 0 : firstPane.height + splitPane.handle
            width: splitPane.sideBySide ? Math.max(0, splitPane.width - x) : splitPane.width
            height: splitPane.sideBySide ? splitPane.height : Math.max(0, splitPane.height - y)
        }
    }

    component LeafPane: Item {
        id: leafPane
        property var node
        property int tabIndex: 0
        property bool splitTab: false
        readonly property bool paneFocused: node && node.id === sessions.focusedPaneId && tabIndex === sessions.currentIndex
        readonly property int inset: leafPane.splitTab ? 6 : 0
        onPaneFocusedChanged: {
            if (paneFocused && !controls.settingsOpen && root.renamingIndex < 0 && !root.menuOpen)
                term.forceActiveFocus();
        }
        onNodeChanged: {
            if (leafPane.node)
                root.registerTerm(leafPane.node.id, term);
        }

        Rectangle {
            anchors.fill: parent
            color: "transparent"
            border.width: leafPane.splitTab ? 1 : 0
            border.color: leafPane.paneFocused ? "#7aa2f7" : "#313244"
            z: 2
        }

        TerminalView {
            id: term
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.leftMargin: leafPane.inset
            anchors.topMargin: leafPane.inset
            anchors.bottomMargin: leafPane.inset
            width: Math.max(0, parent.width - 12 - leafPane.inset * 2)
            bridge: leafPane.node && leafPane.node.bridge ? leafPane.node.bridge : null
            background: settings.background
            font: settings.font
            focus: leafPane.paneFocused && !controls.settingsOpen && root.renamingIndex < 0 && !root.menuOpen
            onContextMenuRequested: (x, y) => {
                if (!leafPane.node)
                    return;
                sessions.focusPane(leafPane.node.id);
                const point = term.mapToItem(drawer, x, y);
                root.openContextMenu(leafPane.tabIndex, leafPane.node.id, point.x, point.y);
            }
            onActiveFocusChanged: {
                if (activeFocus && leafPane.node)
                    sessions.focusPane(leafPane.node.id);
            }
            Component.onCompleted: {
                if (leafPane.node)
                    root.registerTerm(leafPane.node.id, term);
            }
            Component.onDestruction: {
                if (leafPane.node)
                    root.unregisterTerm(leafPane.node.id, term);
            }
            Keys.onPressed: (event) => {
                if (!leafPane.node || !leafPane.node.bridge)
                    return;
                root.handleTerminalKey(term, leafPane.node.bridge, event);
            }
        }

        Item {
            id: scrollTrack
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.rightMargin: leafPane.inset
            anchors.topMargin: leafPane.inset
            anchors.bottomMargin: leafPane.inset
            width: 12
            visible: !!(leafPane.node && leafPane.node.bridge && leafPane.node.bridge.totalLines > leafPane.node.bridge.rows)

            readonly property int maxScroll: leafPane.node && leafPane.node.bridge
                ? Math.max(0, leafPane.node.bridge.totalLines - leafPane.node.bridge.rows) : 0
            readonly property real thumbH: leafPane.node && leafPane.node.bridge
                ? Math.max(24, height * leafPane.node.bridge.rows / Math.max(1, leafPane.node.bridge.totalLines)) : 24
            readonly property real thumbY: maxScroll <= 0 ? height - thumbH
                : (height - thumbH) * (1 - leafPane.node.bridge.scrollOffset / maxScroll)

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
                    if (!leafPane.node || !leafPane.node.bridge || scrollTrack.maxScroll <= 0)
                        return;
                    const travel = Math.max(1, scrollTrack.height - scrollTrack.thumbH);
                    const ratio = Math.max(0, Math.min(1, (mouseY - scrollTrack.thumbH / 2) / travel));
                    leafPane.node.bridge.scrollOffset = Math.round((1 - ratio) * scrollTrack.maxScroll);
                }
                onPressed: (mouse) => {
                    if (leafPane.node)
                        sessions.focusPane(leafPane.node.id);
                    apply(mouse.y);
                }
                onPositionChanged: (mouse) => {
                    if (pressed)
                        apply(mouse.y);
                }
            }
        }

        Rectangle {
            visible: leafPane.splitTab
            anchors.right: scrollTrack.left
            anchors.top: parent.top
            anchors.topMargin: 4
            anchors.rightMargin: 4
            width: 16
            height: 16
            radius: 3
            z: 3
            color: closePaneArea.containsMouse ? "#414357" : "#2a2b3c"
            Text {
                anchors.centerIn: parent
                text: "×"
                color: "#c0caf5"
                font.pixelSize: 12
            }
            MouseArea {
                id: closePaneArea
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: {
                    if (!leafPane.node)
                        return;
                    sessions.focusPane(leafPane.node.id);
                    sessions.closeFocusedPane();
                }
            }
        }
    }

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            Item {
                id: terminalStack
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.leftMargin: 10
                Layout.rightMargin: 10
                Layout.topMargin: 10
                Layout.bottomMargin: 6
                Repeater {
                    model: sessions.tabCount
                    delegate: PaneTree {
                        required property int index
                        anchors.fill: parent
                        visible: index === sessions.currentIndex
                        node: sessions.tabs[index] ? sessions.tabs[index].root : null
                        tabIndex: index
                        splitTab: sessions.tabs[index] && sessions.tabs[index].root
                            && sessions.tabs[index].root.type === "split"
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
                        const nextH = Math.round(startH + (y - startY));
                        settings.setDrawerPixelSize(drawer.width, nextH, root.screenW, root.screenH);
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

                Repeater {
                    model: sessions.tabs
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
                            acceptedButtons: Qt.LeftButton | Qt.RightButton
                            onClicked: (mouse) => {
                                if (mouse.button === Qt.RightButton) {
                                    sessions.currentIndex = modelData.index;
                                    const paneId = sessions.tabs[modelData.index] ? sessions.tabs[modelData.index].focusedId : 0;
                                    const point = tab.mapToItem(drawer, mouse.x, mouse.y);
                                    root.openContextMenu(modelData.index, paneId, point.x, point.y);
                                    return;
                                }
                                sessions.currentIndex = modelData.index;
                            }
                            onDoubleClicked: root.beginRename(modelData.index, modelData.title || ("Shell " + (modelData.index + 1)))
                        }
                    }
                }

                Item { Layout.fillWidth: true }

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
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 52
            anchors.right: parent.right
            width: Math.min(560, Math.max(440, parent.width * 0.42))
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
            anchors.fill: parent
            visible: root.menuOpen
            z: 19
            onClicked: root.closeContextMenu()
            onPressed: root.closeContextMenu()
        }

        Rectangle {
            id: contextMenu
            visible: root.menuOpen
            z: 20
            width: 196
            height: Math.max(268, menuColumn.implicitHeight + 12)
            radius: 6
            color: "#1a1b26"
            border.color: "#313244"
            border.width: 1

            Column {
                id: menuColumn
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 6
                spacing: 2

                Text {
                    leftPadding: 8
                    topPadding: 4
                    bottomPadding: 2
                    text: "Tab"
                    color: "#7aa2f7"
                    font.pixelSize: 10
                }
                Repeater {
                    model: [
                        { action: "newTab", label: "New tab", enabled: true },
                        { action: "renameTab", label: "Rename tab", enabled: true },
                        { action: "closeTab", label: "Close tab", enabled: true }
                    ]
                    delegate: Rectangle {
                        required property var modelData
                        width: menuColumn.width
                        height: 26
                        radius: 4
                        color: tabMenuHover.containsMouse ? "#313244" : "transparent"
                        Text {
                            anchors.left: parent.left
                            anchors.leftMargin: 8
                            anchors.verticalCenter: parent.verticalCenter
                            text: modelData.label
                            color: "#c0caf5"
                            font.pixelSize: 12
                        }
                        MouseArea {
                            id: tabMenuHover
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.runMenuAction(modelData.action)
                        }
                    }
                }

                Rectangle {
                    width: menuColumn.width
                    height: 1
                    color: "#313244"
                }
                Text {
                    leftPadding: 8
                    topPadding: 4
                    bottomPadding: 2
                    text: "Window"
                    color: "#7aa2f7"
                    font.pixelSize: 10
                }
                Repeater {
                    model: [
                        { action: "copy", label: "Copy", enabled: root.menuHasSelection },
                        { action: "paste", label: "Paste", enabled: true },
                        { action: "splitVertical", label: "Split vertically", enabled: true },
                        { action: "splitHorizontal", label: "Split horizontally", enabled: true },
                        { action: "closeWindow", label: "Close window", enabled: true }
                    ]
                    delegate: Rectangle {
                        required property var modelData
                        width: menuColumn.width
                        height: 26
                        radius: 4
                        color: windowMenuHover.containsMouse && modelData.enabled ? "#313244" : "transparent"
                        Text {
                            anchors.left: parent.left
                            anchors.leftMargin: 8
                            anchors.verticalCenter: parent.verticalCenter
                            text: modelData.label
                            color: modelData.enabled ? "#c0caf5" : "#565f89"
                            font.pixelSize: 12
                        }
                        MouseArea {
                            id: windowMenuHover
                            anchors.fill: parent
                            hoverEnabled: true
                            enabled: modelData.enabled
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.runMenuAction(modelData.action)
                        }
                    }
                }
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
                const nextW = Math.round(startW - (x - startX) * 2);
                settings.setDrawerPixelSize(nextW, drawer.height, root.screenW, root.screenH);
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
                const nextW = Math.round(startW + (x - startX) * 2);
                settings.setDrawerPixelSize(nextW, drawer.height, root.screenW, root.screenH);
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
        enabled: root.menuOpen
        onActivated: root.closeContextMenu()
    }

    Shortcut {
        sequence: "Esc"
        enabled: controls.settingsOpen && !root.menuOpen && !(settingsLoader.item && (settingsLoader.item.capturingShortcut || settingsLoader.item.pickingColor))
        onActivated: controls.closeSettings()
    }

    Component.onCompleted: {
        if (controls.drawerOpen)
            openDrawer();
    }
}
