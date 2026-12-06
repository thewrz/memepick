import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

GridView {
    id: grid

    readonly property int columns: 4

    // Nothing plays or scrolls its caption unless this grid is actually on screen.
    readonly property bool live: visible && picker.open

    /** A tile was selected by pointing at it, rather than by being the first result. */
    signal handPicked

    clip: true
    cellWidth: Math.floor(width / columns)
    cellHeight: Math.round(cellWidth * 0.78) + captionMetrics.height + Kirigami.Units.smallSpacing
    cacheBuffer: cellHeight * 2
    // Scrolling a large folder recycles tiles instead of building new ones.
    reuseItems: true
    boundsBehavior: Flickable.StopAtBounds
    highlightMoveDuration: 0
    model: mediaModel
    delegate: MediaTile {
        width: grid.cellWidth
        height: grid.cellHeight
        current: GridView.isCurrentItem && grid.live
        starred: picker.favoritesRevision >= 0 && picker.isFavorite("media", path)
        onStarToggled: picker.toggleFavorite(index)
        onHovered: {
            grid.currentIndex = index;
            grid.handPicked();
        }
        onChosen: modifiers => picker.choose(index, modifiers)
    }

    FontMetrics {
        id: captionMetrics

        font: Kirigami.Theme.smallFont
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
        text: mediaModel.total === 0 ? qsTr("No images or videos to pick from") : qsTr("Nothing matches “%1”").arg(picker.query)
        explanation: mediaModel.total === 0 ? (picker.directories.length > 0 ? picker.directories.join("\n") : qsTr("No folder has been chosen yet.")) : ""
        helpfulAction: Kirigami.Action {
            enabled: mediaModel.total === 0
            icon.name: "configure"
            text: qsTr("Choose folders…")
            onTriggered: picker.openSettings()
        }
    }
}
