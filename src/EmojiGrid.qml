import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

GridView {
    id: grid

    readonly property int columns: 10

    // Nothing plays or scrolls its caption unless this grid is actually on screen.
    readonly property bool live: visible && picker.open

    clip: true
    cellWidth: Math.floor(width / columns)
    cellHeight: Math.round(cellWidth * 0.78) + captionMetrics.height + Kirigami.Units.smallSpacing
    reuseItems: true
    boundsBehavior: Flickable.StopAtBounds
    highlightMoveDuration: 0
    model: emojiModel
    delegate: EmojiTile {
        width: grid.cellWidth
        height: grid.cellHeight
        current: GridView.isCurrentItem && grid.live
        starred: picker.favoritesRevision >= 0 && picker.isFavorite("emoji", glyph)
        onHovered: grid.currentIndex = index
        onChosen: picker.choose(index, Qt.NoModifier)
        onStarToggled: picker.toggleFavorite(index)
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
