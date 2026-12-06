import QtQuick
import QtQuick.Effects
import org.kde.kirigami as Kirigami

// The selected tile's whole image, floating above the grid. A tile shows a cropped fill; this
// grows out of it to the image's own shape, and is the only place a GIF or a video plays, so a
// folder full of them costs nothing at rest. While the pointer is inside the preview it belongs
// to the preview, so the tiles it covers do not take the selection from under it.
Item {
    id: preview

    /** The grid whose current tile is previewed. It has to cover the same rectangle as this item. */
    required property GridView grid
    /** False keeps the preview down, while a query is still being typed for one. */
    property bool allowed: false

    // Emoji tiles have no frame and are never previewed.
    readonly property Item tile: grid.currentItem && grid.currentItem.frame ? grid.currentItem : null
    readonly property rect tileRect: tile ? Qt.rect(tile.x - grid.contentX + tile.frame.x, tile.y - grid.contentY + tile.frame.y, tile.frame.width, tile.frame.height) : Qt.rect(0, 0, 0, 0)
    readonly property rect target: tile ? picker.previewRect(tileRect, tile.previewShape, Qt.rect(0, 0, width, height)) : Qt.rect(0, 0, 0, 0)
    readonly property bool shown: allowed && target.width > 0
    /** 0 while the preview still has its tile's rectangle, 1 once it has grown to its own. */
    property real growth: 0
    readonly property real corner: Kirigami.Units.cornerRadius * 1.5

    function grown(from: real, to: real): real {
        return from + (to - from) * growth;
    }

    /**
     * What to play or show if the previewed tile is of @p kind, and nothing otherwise. Kind and
     * source are read together, so a player is never handed the next tile's file of another kind.
     */
    function sourceFor(kind: string): url {
        return shown && tile.kind === kind ? tile.playSource : "";
    }

    onTileChanged: grow.restart()
    onShownChanged: {
        if (shown) {
            grow.restart();
        }
    }

    NumberAnimation {
        id: grow

        target: preview
        property: "growth"
        from: 0
        to: 1
        duration: Kirigami.Units.shortDuration
        easing.type: Easing.OutCubic
    }

    Item {
        id: frame

        visible: preview.shown
        x: preview.grown(preview.tileRect.x, preview.target.x)
        y: preview.grown(preview.tileRect.y, preview.target.y)
        width: preview.grown(preview.tileRect.width, preview.target.width)
        height: preview.grown(preview.tileRect.height, preview.target.height)

        Kirigami.ShadowedRectangle {
            anchors.fill: parent
            radius: preview.corner
            color: Kirigami.Theme.alternateBackgroundColor
            shadow.size: Kirigami.Units.gridUnit
            shadow.yOffset: Kirigami.Units.smallSpacing
            shadow.color: Qt.rgba(0, 0, 0, 0.5)
        }

        Item {
            id: content

            anchors.fill: parent
            layer.enabled: true
            layer.effect: MultiEffect {
                maskEnabled: true
                maskSource: mask
            }

            // Already loaded for the tile, so there is something to show at once.
            Image {
                anchors.fill: parent
                fillMode: Image.PreserveAspectCrop
                source: preview.tile ? preview.tile.thumbnail : ""
            }

            // A thumbnail is only tile sized; a still is read again at the size it is shown.
            Image {
                anchors.fill: parent
                asynchronous: true
                autoTransform: true
                fillMode: Image.PreserveAspectCrop
                source: preview.sourceFor("still")
                sourceSize: Qt.size(preview.target.width, preview.target.height)
            }

            Loader {
                anchors.fill: parent
                active: preview.sourceFor("animated").toString() !== ""
                sourceComponent: AnimatedImage {
                    fillMode: Image.PreserveAspectCrop
                    source: preview.sourceFor("animated")
                }
            }

            Loader {
                id: video

                anchors.fill: parent
                active: preview.sourceFor("video").toString() !== ""
                source: active ? Qt.resolvedUrl("VideoPreview.qml") : ""

                Binding {
                    target: video.item
                    property: "source"
                    value: preview.sourceFor("video")
                    when: video.status === Loader.Ready
                }
            }
        }

        Item {
            id: mask

            anchors.fill: parent
            layer.enabled: true
            visible: false

            Rectangle {
                anchors.fill: parent
                radius: preview.corner
            }
        }

        Rectangle {
            anchors.fill: parent
            radius: preview.corner
            color: "transparent"
            border.width: 2
            border.color: Kirigami.Theme.highlightColor
        }

        // Without this the pointer would select every tile it crosses on its way to the star.
        // Outside the preview the grid has the pointer again; the wheel scrolls it from anywhere.
        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: mouse => preview.tile.chosen(mouse.modifiers)
        }

        // The preview covers the tile's own star, so it carries one in the same corner.
        StarButton {
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.margins: Kirigami.Units.smallSpacing * 1.5
            starred: preview.tile ? preview.tile.starred : false
            onToggled: preview.tile.starToggled()
        }
    }
}
