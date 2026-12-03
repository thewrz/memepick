import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.layershell as LayerShell

Window {
    id: root

    readonly property int columns: 4
    readonly property color hairline: Kirigami.ColorUtils.linearInterpolation(Kirigami.Theme.backgroundColor, Kirigami.Theme.textColor, 0.14)

    function chooseCurrent(asFile: bool) {
        picker.choose(grid.currentIndex, asFile);
    }

    visible: picker.open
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

    onVisibleChanged: {
        if (!visible) {
            return;
        }
        search.clear();
        grid.currentIndex = 0;
        grid.positionViewAtBeginning();
        search.forceActiveFocus();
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
                    placeholderText: mediaModel.total > 0 ? qsTr("Search %1 memes").arg(mediaModel.total) : qsTr("Search")
                    onTextChanged: {
                        mediaModel.query = text;
                        grid.currentIndex = 0;
                    }

                    Keys.onEscapePressed: picker.dismiss()
                    Keys.onUpPressed: grid.moveCurrentIndexUp()
                    Keys.onDownPressed: grid.moveCurrentIndexDown()
                    Keys.onLeftPressed: grid.moveCurrentIndexLeft()
                    Keys.onRightPressed: grid.moveCurrentIndexRight()
                    Keys.onTabPressed: grid.moveCurrentIndexRight()
                    Keys.onBacktabPressed: grid.moveCurrentIndexLeft()
                    Keys.onReturnPressed: event => root.chooseCurrent(event.modifiers & Qt.ShiftModifier)
                    Keys.onEnterPressed: event => root.chooseCurrent(event.modifiers & Qt.ShiftModifier)
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                color: root.hairline
            }

            GridView {
                id: grid

                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.margins: Kirigami.Units.smallSpacing * 2
                clip: true
                cellWidth: Math.floor(width / root.columns)
                cellHeight: Math.round(cellWidth * 0.78)
                cacheBuffer: cellHeight * 2
                boundsBehavior: Flickable.StopAtBounds
                keyNavigationWraps: false
                highlightMoveDuration: 0
                model: mediaModel
                delegate: MediaTile {
                    width: grid.cellWidth
                    height: grid.cellHeight
                    current: GridView.isCurrentItem
                    onHovered: grid.currentIndex = index
                    onChosen: asFile => picker.choose(index, asFile)
                }

                QQC2.ScrollBar.vertical: QQC2.ScrollBar {}

                Kirigami.PlaceholderMessage {
                    anchors.centerIn: parent
                    width: parent.width - Kirigami.Units.gridUnit * 4
                    visible: grid.count === 0
                    icon.name: mediaModel.total === 0 ? "folder-pictures" : "search"
                    text: mediaModel.total === 0 ? qsTr("No images or videos in this folder") : qsTr("Nothing matches “%1”").arg(search.text)
                    explanation: mediaModel.total === 0 ? picker.directory : ""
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
                    text: picker.notice || (grid.currentItem ? grid.currentItem.name : "")
                }

                QQC2.Label {
                    color: Kirigami.Theme.disabledTextColor
                    text: qsTr("↵ paste   ⇧↵ paste as file   esc close")
                }

                QQC2.ToolButton {
                    icon.name: "document-open-folder"
                    display: QQC2.AbstractButton.IconOnly
                    text: qsTr("Choose folder…")
                    focusPolicy: Qt.NoFocus
                    onClicked: picker.browseForDirectory()

                    QQC2.ToolTip.text: qsTr("Choose folder (now: %1)").arg(picker.directory)
                    QQC2.ToolTip.visible: hovered
                    QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
                }
            }
        }
    }
}
