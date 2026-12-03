import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

GridView {
    id: grid

    readonly property int columns: 4

    clip: true
    cellWidth: Math.floor(width / columns)
    cellHeight: Math.round(cellWidth * 0.78)
    cacheBuffer: cellHeight * 2
    boundsBehavior: Flickable.StopAtBounds
    highlightMoveDuration: 0
    model: mediaModel
    delegate: MediaTile {
        width: grid.cellWidth
        height: grid.cellHeight
        current: GridView.isCurrentItem
        onHovered: grid.currentIndex = index
        onChosen: asFile => picker.choose(index, asFile)
    }

    Connections {
        target: mediaModel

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
        icon.name: mediaModel.total === 0 ? "folder-pictures" : "search"
        text: mediaModel.total === 0 ? qsTr("No images or videos in this folder") : qsTr("Nothing matches “%1”").arg(picker.query)
        explanation: mediaModel.total === 0 ? picker.directory : ""
    }
}
