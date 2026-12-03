import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

GridView {
    id: grid

    readonly property int columns: 10

    clip: true
    cellWidth: Math.floor(width / columns)
    cellHeight: Math.round(cellWidth * 0.78) + captionMetrics.height + Kirigami.Units.smallSpacing
    reuseItems: true
    boundsBehavior: Flickable.StopAtBounds
    highlightMoveDuration: 0
    model: emojiModel
    delegate: Item {
        id: cell

        required property int index
        required property string glyph
        required property string name

        width: grid.cellWidth
        height: grid.cellHeight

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
            visible: cell.GridView.isCurrentItem
        }

        Text {
            anchors.centerIn: highlight
            text: cell.glyph
            font.family: "Noto Color Emoji"
            font.pixelSize: Math.round(grid.cellWidth * 0.45)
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
            text: cell.name
            active: cell.GridView.isCurrentItem
        }

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onPositionChanged: grid.currentIndex = cell.index
            onClicked: picker.choose(cell.index, false)
        }
    }

    FontMetrics {
        id: captionMetrics

        font: Kirigami.Theme.smallFont
    }

    Connections {
        target: emojiModel

        function onModelReset() {
            grid.currentIndex = 0;
            grid.positionViewAtBeginning();
        }
    }

    QQC2.ScrollBar.vertical: QQC2.ScrollBar {}

    Kirigami.PlaceholderMessage {
        anchors.centerIn: parent
        width: parent.width - Kirigami.Units.gridUnit * 4
        visible: grid.count === 0
        icon.name: "face-smile"
        text: picker.query ? qsTr("No emoji matches “%1”").arg(picker.query) : qsTr("No emoji dictionary found")
        explanation: picker.query ? "" : qsTr("Emoji search reads the dictionary shipped with Plasma's emoji picker.")
    }
}
