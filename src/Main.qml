import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.layershell as LayerShell

Window {
    id: root

    readonly property GridView grid: grids.children[grids.currentIndex]
    readonly property var modeLabels: ({
            "local": qsTr("Memes"),
            "gif": qsTr("GIFs"),
            "emoji": qsTr("Emoji"),
            "favorites": qsTr("Favorites")
        })
    readonly property color hairline: Kirigami.ColorUtils.linearInterpolation(Kirigami.Theme.backgroundColor, Kirigami.Theme.textColor, 0.14)

    readonly property var gifFormLabels: ({
            "gif": qsTr("GIF"),
            "video": qsTr("video"),
            "link": qsTr("link")
        })

    /** The selection was moved by hand (hover or arrow keys) since the query last changed. */
    property bool handPicked: false

    function chooseCurrent(modifiers: int) {
        picker.choose(grid.currentIndex, modifiers);
    }

    // Set from picker.open below rather than bound: the compositor may close the surface on its
    // own, and an assignment made on its behalf would silently destroy a binding.
    visible: false
    color: "transparent"
    flags: Qt.FramelessWindowHint

    // A full-screen overlay surface: the scrim catches outside clicks, and exclusive keyboard
    // focus means typing lands in the search field the moment the surface maps.
    LayerShell.Window.scope: "memepick"
    LayerShell.Window.layer: LayerShell.Window.LayerOverlay
    LayerShell.Window.anchors: LayerShell.Window.AnchorTop | LayerShell.Window.AnchorBottom | LayerShell.Window.AnchorLeft | LayerShell.Window.AnchorRight
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityExclusive
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.wantsToBeOnActiveScreen: true

    LoggingCategory {
        id: log

        name: "memepick.overlay"
        defaultLogLevel: LoggingCategory.Info
    }

    Connections {
        target: picker

        function onOpenChanged() {
            root.visible = picker.open;
        }

        function onQueryChanged() {
            root.handPicked = false;
        }
    }

    Connections {
        target: root.grid
        // The emoji grid has nothing to preview and no such signal.
        ignoreUnknownSignals: true

        function onHandPicked() {
            root.handPicked = true;
        }
    }

    // Escape must work wherever focus is: the overlay holds the keyboard exclusively, so without
    // it there would be no key left to give the keyboard back.
    Shortcut {
        sequences: [StandardKey.Cancel]
        context: Qt.ApplicationShortcut
        enabled: root.visible
        onActivated: picker.dismiss()
    }

    // Switching away (Alt+Tab, clicking a notification, a window raising itself) has to close the
    // overlay. Left open it stays on top, and because it claims the keyboard exclusively the
    // compositor hands the keyboard straight back to it, away from the window just switched to.
    onActiveChanged: {
        console.info(log, "window", active ? "has keyboard focus" : "lost keyboard focus", "- visible:", visible);
        if (active) {
            focusLost.stop();
        } else if (visible) {
            focusLost.restart();
        }
    }

    Timer {
        id: focusLost

        // Long enough to ignore a blink of focus, far shorter than anyone can switch back.
        interval: 100
        onTriggered: {
            if (root.visible && !root.active) {
                console.info(log, "keyboard focus went elsewhere; closing instead of taking it back");
                picker.dismiss();
            }
        }
    }
    onActiveFocusItemChanged: {
        // No item has focus while the window itself does not; that is not a stray focus.
        if (!visible || !active || activeFocusItem === search) {
            return;
        }
        console.info(log, "focus inside the overlay moved to", activeFocusItem, "- returning it to the search field");
        search.forceActiveFocus();
    }

    onVisibleChanged: {
        console.info(log, "window", visible ? "shown" : "hidden");
        if (!visible) {
            picker.overlayClosedExternally();
            return;
        }
        search.clear();
        search.forceActiveFocus();
        handPicked = false;
        appear.restart();
    }

    Kirigami.Theme.colorSet: Kirigami.Theme.View
    Kirigami.Theme.inherit: false

    Rectangle {
        anchors.fill: parent
        color: Qt.rgba(0, 0, 0, 0.32)
        opacity: card.opacity

        TapHandler {
            onTapped: picker.dismiss()
        }
    }

    Kirigami.ShadowedRectangle {
        id: card

        anchors.centerIn: parent
        width: Math.min(Kirigami.Units.gridUnit * 46, root.width - Kirigami.Units.gridUnit * 4)
        height: Math.min(Kirigami.Units.gridUnit * 34, root.height - Kirigami.Units.gridUnit * 4)
        radius: Kirigami.Units.cornerRadius * 2
        color: Kirigami.Theme.backgroundColor
        border.width: 1
        border.color: root.hairline
        shadow.size: Kirigami.Units.gridUnit * 2
        shadow.yOffset: Kirigami.Units.smallSpacing * 2
        shadow.color: Qt.rgba(0, 0, 0, 0.45)

        ParallelAnimation {
            id: appear

            NumberAnimation {
                target: card
                property: "opacity"
                from: 0
                to: 1
                duration: Kirigami.Units.shortDuration
                easing.type: Easing.OutCubic
            }
            NumberAnimation {
                target: card
                property: "scale"
                from: 0.97
                to: 1
                duration: Kirigami.Units.shortDuration
                easing.type: Easing.OutCubic
            }
        }

        // Swallow clicks so they do not reach the scrim and dismiss the picker.
        TapHandler {}

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            RowLayout {
                Layout.margins: Kirigami.Units.largeSpacing * 1.5
                spacing: Kirigami.Units.largeSpacing

                Kirigami.Icon {
                    source: "search"
                    implicitWidth: Kirigami.Units.iconSizes.smallMedium
                    implicitHeight: Kirigami.Units.iconSizes.smallMedium
                    opacity: 0.7
                }

                QQC2.TextField {
                    id: search

                    Layout.fillWidth: true
                    background: null
                    font.pointSize: Kirigami.Theme.defaultFont.pointSize * 1.35
                    placeholderText: {
                        if (picker.mode === "gif") {
                            // KLIPY's attribution rules ask for exactly this placeholder.
                            return qsTr("Search KLIPY");
                        }
                        if (picker.mode === "local" && mediaModel.total > 0) {
                            return qsTr("Search %1 memes").arg(mediaModel.total);
                        }
                        return qsTr("Search %1").arg(root.modeLabels[picker.mode].toLowerCase());
                    }
                    onTextChanged: picker.query = text

                    Keys.onUpPressed: {
                        root.grid.moveCurrentIndexUp();
                        root.handPicked = true;
                    }
                    Keys.onDownPressed: {
                        root.grid.moveCurrentIndexDown();
                        root.handPicked = true;
                    }
                    Keys.onLeftPressed: {
                        root.grid.moveCurrentIndexLeft();
                        root.handPicked = true;
                    }
                    Keys.onRightPressed: {
                        root.grid.moveCurrentIndexRight();
                        root.handPicked = true;
                    }
                    Keys.onPressed: event => {
                        if (event.key === Qt.Key_D && (event.modifiers & Qt.ControlModifier)) {
                            picker.toggleFavorite(root.grid.currentIndex);
                            event.accepted = true;
                        }
                    }
                    Keys.onTabPressed: picker.cycleMode(1)
                    Keys.onBacktabPressed: picker.cycleMode(-1)
                    Keys.onReturnPressed: event => root.chooseCurrent(event.modifiers)
                    Keys.onEnterPressed: event => root.chooseCurrent(event.modifiers)
                }

                Repeater {
                    model: picker.modes

                    QQC2.ToolButton {
                        required property string modelData

                        text: root.modeLabels[modelData]
                        checked: picker.mode === modelData
                        focusPolicy: Qt.NoFocus
                        onClicked: picker.mode = modelData
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                color: root.hairline
            }

            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.margins: Kirigami.Units.smallSpacing * 2

                StackLayout {
                    id: grids

                    anchors.fill: parent
                    currentIndex: picker.modes.indexOf(picker.mode)

                    MediaGrid {}
                    GifGrid {}
                    EmojiGrid {}
                    FavoritesGrid {}
                }

                MediaPreview {
                    anchors.fill: parent
                    grid: root.grid
                    // The first result waits for the search to settle; a selection made by hand does not.
                    allowed: root.grid.live && !appear.running && (picker.searchSettled || root.handPicked)
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                color: root.hairline
            }

            RowLayout {
                Layout.leftMargin: Kirigami.Units.largeSpacing * 1.5
                Layout.rightMargin: Kirigami.Units.largeSpacing
                Layout.topMargin: Kirigami.Units.smallSpacing
                Layout.bottomMargin: Kirigami.Units.smallSpacing
                spacing: Kirigami.Units.largeSpacing

                QQC2.Label {
                    Layout.fillWidth: true
                    elide: Text.ElideMiddle
                    color: picker.notice ? Kirigami.Theme.neutralTextColor : Kirigami.Theme.disabledTextColor
                    text: picker.notice || (root.grid.currentItem ? root.grid.currentItem.name : "")
                }

                QQC2.Label {
                    color: Kirigami.Theme.disabledTextColor
                    text: {
                        const enter = picker.pasteMethod === "manual" ? qsTr("copy") : qsTr("paste");
                        if (picker.mode === "gif") {
                            const forms = picker.gifFormOrder.map(form => root.gifFormLabels[form]);
                            return qsTr("%1/%2 searches left   ⇥ mode   ↵ %3   ⇧↵ %4   ^↵ %5   ^D star   esc close").arg(gifModel.requestsLeft).arg(gifModel.requestLimit).arg(forms[0]).arg(forms[1]).arg(forms[2]);
                        }
                        if (picker.mode === "emoji") {
                            return qsTr("⇥ mode   ↵ %1   ^D star   esc close").arg(enter);
                        }
                        return qsTr("⇥ mode   ↵ %1   ⇧↵ as file   ^D star   esc close").arg(enter);
                    }
                }

                QQC2.ToolButton {
                    icon.name: "configure"
                    display: QQC2.AbstractButton.IconOnly
                    text: qsTr("Settings…")
                    focusPolicy: Qt.NoFocus
                    onClicked: picker.openSettings()

                    QQC2.ToolTip.text: text
                    QQC2.ToolTip.visible: hovered
                    QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
                }
            }
        }
    }
}
