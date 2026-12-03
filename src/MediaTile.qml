import QtQuick
import QtQuick.Effects
import org.kde.kirigami as Kirigami

Item {
    id: tile

    required property int index
    required property string path
    required property string name
    required property string caption
    required property string kind
    required property string thumbnail
    property bool current: false
    property bool starred: false

    /** What the tile plays while selected; a local file's own URL unless the model supplies one. */
    property url playSource: "file://" + path.split("/").map(encodeURIComponent).join("/")
    /** Off where every tile is a GIF and the badge would say nothing. */
    property bool showBadge: true
    readonly property real corner: Kirigami.Units.cornerRadius * 1.5

    signal hovered
    /** @p alternate asks for the item's other form; see Picker::choose(). */
    signal chosen(bool alternate)
    signal starToggled

    Item {
        id: content

        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: label.top
        anchors.margins: Kirigami.Units.smallSpacing
        scale: tile.current ? 1 : 0.965
        layer.enabled: true
        layer.effect: MultiEffect {
            maskEnabled: true
            maskSource: mask
        }

        Behavior on scale {
            NumberAnimation {
                duration: Kirigami.Units.shortDuration
                easing.type: Easing.OutCubic
            }
        }

        Rectangle {
            anchors.fill: parent
            color: Kirigami.Theme.alternateBackgroundColor
        }

        Image {
            id: thumbnail

            anchors.fill: parent
            asynchronous: true
            fillMode: Image.PreserveAspectCrop
            source: tile.thumbnail
            opacity: status === Image.Ready ? 1 : 0

            Behavior on opacity {
                NumberAnimation {
                    duration: Kirigami.Units.shortDuration
                }
            }
        }

        Kirigami.Icon {
            anchors.centerIn: parent
            width: Kirigami.Units.iconSizes.large
            height: width
            visible: thumbnail.status === Image.Error
            source: tile.kind === "video" ? "video-x-generic" : "image-x-generic"
            opacity: 0.5
        }

        // Only the selected tile plays, so a folder full of GIFs and clips costs nothing at rest.
        Loader {
            anchors.fill: parent
            active: tile.current && tile.kind === "animated"
            sourceComponent: AnimatedImage {
                fillMode: Image.PreserveAspectCrop
                source: tile.playSource
            }
        }

        Loader {
            anchors.fill: parent
            active: tile.current && tile.kind === "video"
            source: active ? Qt.resolvedUrl("VideoPreview.qml") : ""
            onLoaded: item.source = tile.playSource
        }

        Rectangle {
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.margins: Kirigami.Units.smallSpacing * 1.5
            visible: tile.showBadge && tile.kind !== "still"
            width: badge.implicitWidth + Kirigami.Units.smallSpacing * 2
            height: badge.implicitHeight + Kirigami.Units.smallSpacing
            radius: height / 2
            color: Qt.rgba(0, 0, 0, 0.6)

            Text {
                id: badge

                anchors.centerIn: parent
                color: "white"
                font: Kirigami.Theme.smallFont
                text: tile.kind === "video" ? "▶" : "GIF"
            }
        }
    }

    Item {
        id: mask

        anchors.fill: content
        layer.enabled: true
        visible: false

        Rectangle {
            anchors.fill: parent
            radius: tile.corner
        }
    }

    Rectangle {
        anchors.fill: content
        scale: content.scale
        radius: tile.corner
        color: "transparent"
        border.width: 2
        border.color: Kirigami.Theme.highlightColor
        visible: tile.current
    }

    Caption {
        id: label

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.leftMargin: Kirigami.Units.smallSpacing * 2
        anchors.rightMargin: Kirigami.Units.smallSpacing * 2
        anchors.bottomMargin: Kirigami.Units.smallSpacing
        text: tile.caption
        active: tile.current
    }

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onPositionChanged: tile.hovered()
        onClicked: mouse => tile.chosen(mouse.modifiers & Qt.ShiftModifier)
    }

    StarButton {
        anchors.top: content.top
        anchors.left: content.left
        anchors.margins: Kirigami.Units.smallSpacing * 1.5
        visible: tile.current || tile.starred
        starred: tile.starred
        onToggled: tile.starToggled()
    }
}
