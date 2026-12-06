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
    reuseItems: true
    boundsBehavior: Flickable.StopAtBounds
    highlightMoveDuration: 0
    model: gifModel
    // contentY > 0 tells real scrolling apart from a grid that is "at the end" only because it
    // has not been laid out yet.
    onAtYEndChanged: {
        if (atYEnd && contentY > 0) {
            gifModel.loadMore();
        }
    }
    delegate: MediaTile {
        required property url play
        required property string slug

        width: grid.cellWidth
        height: grid.cellHeight
        current: GridView.isCurrentItem && grid.live
        showBadge: false
        playSource: play
        starred: picker.favoritesRevision >= 0 && picker.isFavorite("gif", slug)
        onHovered: {
            grid.currentIndex = index;
            grid.handPicked();
        }
        onChosen: modifiers => picker.choose(index, modifiers)
        onStarToggled: picker.toggleFavorite(index)
    }

    FontMetrics {
        id: captionMetrics

        font: Kirigami.Theme.smallFont
    }

    Connections {
        target: gifModel

        function onModelReset() {
            grid.currentIndex = 0;
            grid.positionViewAtBeginning();
        }
    }

    QQC2.ScrollBar.vertical: QQC2.ScrollBar {}

    QQC2.BusyIndicator {
        anchors.centerIn: parent
        running: gifModel.loading && grid.count === 0
        visible: running
    }

    Kirigami.PlaceholderMessage {
        anchors.centerIn: parent
        width: parent.width - Kirigami.Units.gridUnit * 4
        visible: grid.count === 0 && !gifModel.loading
        icon.name: gifModel.configured && !gifModel.error ? "search" : "network-disconnect"
        text: {
            if (!gifModel.configured) {
                return qsTr("GIF search needs a KLIPY API key");
            }
            if (gifModel.error) {
                return qsTr("KLIPY could not be searched");
            }
            return qsTr("No GIF matches “%1”").arg(picker.query);
        }
        explanation: gifModel.configured ? gifModel.error : qsTr("Create a free key at klipy.com, then paste it into the settings.")
        helpfulAction: Kirigami.Action {
            enabled: !gifModel.configured
            icon.name: "configure"
            text: qsTr("Open settings…")
            onTriggered: picker.openSettings()
        }
    }
}
