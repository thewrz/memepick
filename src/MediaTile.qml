import QtQuick
import QtQuick.Effects
import QtMultimedia
import org.kde.kirigami as Kirigami

Item {
    id: tile

    required property int index
    required property string path
    required property string name
    required property string kind
    required property string thumbnail
    property bool current: false

    readonly property url fileUrl: "file://" + path.split("/").map(encodeURIComponent).join("/")
    readonly property real corner: Kirigami.Units.cornerRadius * 1.5

    signal hovered
    signal chosen(bool asFile)

    Item {
        id: content

        anchors.fill: parent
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
                source: tile.fileUrl
            }
        }

        Loader {
            anchors.fill: parent
            active: tile.current && tile.kind === "video"
            sourceComponent: VideoOutput {
                id: videoOutput

                fillMode: VideoOutput.PreserveAspectCrop

                MediaPlayer {
                    source: tile.fileUrl
                    videoOutput: videoOutput
                    loops: MediaPlayer.Infinite
                    Component.onCompleted: play()
                }
            }
        }

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: caption.implicitHeight + Kirigami.Units.largeSpacing * 2
            visible: tile.current
            gradient: Gradient {
                GradientStop {
                    position: 0
                    color: "transparent"
                }
                GradientStop {
                    position: 1
                    color: Qt.rgba(0, 0, 0, 0.75)
                }
            }

            Text {
                id: caption

                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.margins: Kirigami.Units.smallSpacing * 1.5
                color: "white"
                elide: Text.ElideMiddle
                font: Kirigami.Theme.smallFont
                text: tile.name
            }
        }

        Rectangle {
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.margins: Kirigami.Units.smallSpacing * 1.5
            visible: tile.kind !== "still"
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

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onPositionChanged: tile.hovered()
        onClicked: mouse => tile.chosen(mouse.modifiers & Qt.ShiftModifier)
    }
}
