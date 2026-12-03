import QtQuick
import org.kde.kirigami as Kirigami

Item {
    id: tile

    required property int index
    required property string glyph
    required property string name
    property bool current: false
    property bool starred: false

    signal hovered
    signal chosen
    signal starToggled

    Rectangle {
        id: highlight

        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: label.top
        anchors.margins: Kirigami.Units.smallSpacing / 2
        radius: Kirigami.Units.cornerRadius
        color: Kirigami.Theme.highlightColor
        opacity: 0.3
        visible: tile.current
    }

    Text {
        anchors.centerIn: highlight
        text: tile.glyph
        font.family: "Noto Color Emoji"
        font.pixelSize: Math.round(Math.min(highlight.width, highlight.height) * 0.6)
        renderType: Text.QtRendering
    }

    Caption {
        id: label

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.leftMargin: Kirigami.Units.smallSpacing
        anchors.rightMargin: Kirigami.Units.smallSpacing
        anchors.bottomMargin: Kirigami.Units.smallSpacing
        text: tile.name
        active: tile.current
    }

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onPositionChanged: tile.hovered()
        onClicked: tile.chosen()
    }

    StarButton {
        anchors.top: highlight.top
        anchors.left: highlight.left
        scale: 0.8
        transformOrigin: Item.TopLeft
        visible: tile.current || tile.starred
        starred: tile.starred
        onToggled: tile.starToggled()
    }
}
