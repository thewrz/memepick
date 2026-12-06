import QtQuick
import QtQuick.Controls as QQC2
import Qt.labs.qmlmodels
import org.kde.kirigami as Kirigami

// Starred items of every mode in one grid; each row picks the tile that suits its type.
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
    boundsBehavior: Flickable.StopAtBounds
    highlightMoveDuration: 0
    model: favoritesModel
    delegate: DelegateChooser {
        role: "type"

        DelegateChoice {
            roleValue: "media"

            MediaTile {
                width: grid.cellWidth
                height: grid.cellHeight
                current: GridView.isCurrentItem && grid.live
                starred: true
                onHovered: {
                    grid.currentIndex = index;
                    grid.handPicked();
                }
                onChosen: modifiers => picker.choose(index, modifiers)
                onStarToggled: picker.toggleFavorite(index)
            }
        }

        DelegateChoice {
            roleValue: "gif"

            MediaTile {
                required property url play

                width: grid.cellWidth
                height: grid.cellHeight
                current: GridView.isCurrentItem && grid.live
                starred: true
                playSource: play
                onHovered: {
                    grid.currentIndex = index;
                    grid.handPicked();
                }
                onChosen: modifiers => picker.choose(index, modifiers)
                onStarToggled: picker.toggleFavorite(index)
            }
        }

        DelegateChoice {
            roleValue: "emoji"

            EmojiTile {
                width: grid.cellWidth
                height: grid.cellHeight
                current: GridView.isCurrentItem && grid.live
                starred: true
                onHovered: {
                    grid.currentIndex = index;
                    grid.handPicked();
                }
                onChosen: picker.choose(index, Qt.NoModifier)
                onStarToggled: picker.toggleFavorite(index)
            }
        }
    }

    FontMetrics {
        id: captionMetrics

        font: Kirigami.Theme.smallFont
    }

    Connections {
        target: favoritesModel

        function onModelReset() {
            grid.currentIndex = Math.min(grid.currentIndex, Math.max(0, grid.count - 1));
        }
    }

    QQC2.ScrollBar.vertical: QQC2.ScrollBar {}

    Kirigami.PlaceholderMessage {
        anchors.centerIn: parent
        width: parent.width - Kirigami.Units.gridUnit * 4
        visible: grid.count === 0
        icon.name: "starred-symbolic"
        text: picker.query ? qsTr("No favorite matches “%1”").arg(picker.query) : qsTr("No favorites yet")
        explanation: picker.query ? "" : qsTr("Star anything with the star on its tile, or Ctrl+D on the selection.")
    }
}
