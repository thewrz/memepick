import QtQuick
import QtTest
import "../../src"

// The real tiles and the real preview under a pointer. `picker` and `tallImage` come from
// tests/test_qml.cpp: the first places the preview as the application does, the second is the
// path of an image tall enough for its preview to cover the tiles beside the selected one.
Item {
    id: root

    width: 800
    height: 640

    property int starToggles: 0
    property int chosenIndex: -1

    GridView {
        id: grid

        anchors.fill: parent
        cellWidth: 200
        cellHeight: 160
        model: 24
        delegate: MediaTile {
            required property int modelData

            width: grid.cellWidth
            height: grid.cellHeight
            path: tallImage
            name: "tile" + modelData
            caption: name
            kind: "still"
            thumbnail: "file://" + tallImage
            current: GridView.isCurrentItem
            onHovered: grid.currentIndex = index
            onStarToggled: root.starToggles++
            onChosen: root.chosenIndex = index
        }
    }

    MediaPreview {
        id: preview

        anchors.fill: parent
        grid: grid
        allowed: true
    }

    TestCase {
        name: "PreviewPointer"
        when: windowShown

        readonly property int columns: root.width / grid.cellWidth
        /** The tile every test starts on: second column, second row, so it has neighbours all round. */
        readonly property int startIndex: 5

        function centreOf(index) {
            return Qt.point((index % columns + 0.5) * grid.cellWidth, (Math.floor(index / columns) + 0.5) * grid.cellHeight - grid.contentY);
        }

        function glide(from, to) {
            for (let step = 1; step <= 20; ++step) {
                mouseMove(root, from.x + (to.x - from.x) * step / 20, from.y + (to.y - from.y) * step / 20);
            }
        }

        /** Selects the start tile by hovering it, waits for its preview and returns where the pointer is. */
        function previewTheStartTile() {
            const start = centreOf(startIndex);
            mouseMove(root, start.x, start.y);
            compare(grid.currentIndex, startIndex);
            tryVerify(() => preview.shown && preview.growth === 1, 5000, "the start tile should get a preview");
            return start;
        }

        function pointIsOverThePreview(point) {
            return preview.shown && point.x > preview.target.x && point.x < preview.target.x + preview.target.width && point.y > preview.target.y && point.y < preview.target.y + preview.target.height;
        }

        function init() {
            preview.allowed = true;
            grid.cancelFlick();
            grid.contentY = 0;
            mouseMove(root, root.width - 10, root.height - 10);
            root.starToggles = 0;
            root.chosenIndex = -1;
        }

        function test_thePointerReachesTheStarWithoutChangingTheSelection() {
            const start = previewTheStartTile();
            verify(preview.target.x < grid.cellWidth, "the preview should overlap the tile to its left");

            const star = Qt.point(preview.target.x + 18, preview.target.y + 18);
            verify(star.x < grid.cellWidth, "the star should lie over the tile to the left");
            glide(start, star);
            compare(grid.currentIndex, startIndex);

            mouseClick(root, star.x, star.y);
            compare(root.starToggles, 1);
            compare(root.chosenIndex, -1);
        }

        function test_aClickOnThePreviewPicksWhatItShows() {
            const start = previewTheStartTile();
            const overNeighbour = Qt.point(preview.target.x + preview.target.width - 10, start.y);
            verify(overNeighbour.x > 2 * grid.cellWidth, "the point should lie over the tile to the right");
            glide(start, overNeighbour);
            mouseClick(root, overNeighbour.x, overNeighbour.y);
            compare(root.chosenIndex, startIndex);
        }

        function test_theWheelStillScrollsTheGridFromOverThePreview() {
            const start = previewTheStartTile();
            verify(pointIsOverThePreview(start));
            mouseWheel(root, start.x, start.y, 0, -120);
            tryVerify(() => grid.contentY > 0, 1000, "the grid should scroll under the preview");
        }

        function test_leavingThePreviewHandsThePointerBackToTheGrid() {
            const start = previewTheStartTile();
            const away = centreOf(3);
            verify(!pointIsOverThePreview(away), "the point should lie outside the preview");
            glide(start, away);
            compare(grid.currentIndex, 3);
        }
    }
}
