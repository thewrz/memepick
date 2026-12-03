import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

GridView {
    id: grid

    readonly property int columns: 12

    clip: true
    cellWidth: Math.floor(width / columns)
    cellHeight: cellWidth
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
            anchors.fill: parent
            anchors.margins: Kirigami.Units.smallSpacing / 2
            radius: Kirigami.Units.cornerRadius
            color: Kirigami.Theme.highlightColor
            opacity: 0.3
            visible: cell.GridView.isCurrentItem
        }

        Text {
            anchors.centerIn: parent
            text: cell.glyph
            font.family: "Noto Color Emoji"
            font.pixelSize: Math.round(grid.cellWidth * 0.52)
            renderType: Text.QtRendering
        }

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onPositionChanged: grid.currentIndex = cell.index
            onClicked: picker.choose(cell.index, false)
        }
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
