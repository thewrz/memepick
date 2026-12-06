#include "previewgeometry.h"
#include "searchsettle.h"

#include <QSignalSpy>
#include <QTest>

using namespace std::chrono_literals;

namespace
{
const QSizeF tileSize(200, 150);
/** Four tiles across and three down, like the grid the preview floats over. */
const QRectF grid(0, 0, 800, 450);
const QSizeF square(256, 256);
const QSizeF tall(128, 256);
const QSizeF wide(256, 128);

QRectF tileAt(int column, int row)
{
    return QRectF(QPointF(column * tileSize.width(), row * tileSize.height()), tileSize);
}

qreal shapeOf(const QSizeF &size)
{
    return size.width() / size.height();
}
}

class PreviewTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void thePreviewKeepsTheImagesOwnShape_data()
    {
        QTest::addColumn<QSizeF>("source");
        QTest::newRow("square") << square;
        QTest::newRow("tall") << tall;
        QTest::newRow("wide") << wide;
    }

    void thePreviewKeepsTheImagesOwnShape()
    {
        QFETCH(QSizeF, source);
        const QRectF placed = PreviewGeometry::place(tileAt(1, 1), source, grid);
        QCOMPARE(shapeOf(placed.size()), shapeOf(source));
    }

    void thePreviewCoversTheTileAndThenHalfAgain()
    {
        const QRectF roomy(0, 0, 4000, 4000);
        const QRectF tile(QPointF(2000, 2000), tileSize);
        // Covering a 200x150 tile takes 200x400 of a 1:2 image and 300x150 of a 2:1 one.
        QCOMPARE(PreviewGeometry::place(tile, tall, roomy).size(), QSizeF(300, 600));
        QCOMPARE(PreviewGeometry::place(tile, wide, roomy).size(), QSizeF(450, 225));
    }

    void anInteriorTileGrowsEvenlyInEveryDirection()
    {
        const QRectF tile = tileAt(1, 1);
        const QRectF placed = PreviewGeometry::place(tile, wide, QRectF(-1000, -1000, 3000, 3000));
        QCOMPARE(placed.center(), tile.center());
        QVERIFY(placed.contains(tile));
    }

    void aCornerTileGrowsAwayFromItsCorner()
    {
        QCOMPARE(PreviewGeometry::place(tileAt(0, 0), square, grid).topLeft(), grid.topLeft());
        QCOMPARE(PreviewGeometry::place(tileAt(3, 0), square, grid).topRight(), grid.topRight());
        QCOMPARE(PreviewGeometry::place(tileAt(0, 2), square, grid).bottomLeft(), grid.bottomLeft());
        QCOMPARE(PreviewGeometry::place(tileAt(3, 2), square, grid).bottomRight(), grid.bottomRight());
    }

    void anEdgeTileGrowsAwayFromTheEdgeAndEvenlyAlongIt()
    {
        const QRectF top = PreviewGeometry::place(tileAt(1, 0), square, grid);
        QCOMPARE(top.top(), grid.top());
        QCOMPARE(top.center().x(), tileAt(1, 0).center().x());

        const QRectF left = PreviewGeometry::place(tileAt(0, 1), wide, grid);
        QCOMPARE(left.left(), grid.left());
        QCOMPARE(left.center().y(), tileAt(0, 1).center().y());
    }

    void aPreviewTooLargeForTheGridShrinksButKeepsItsShape()
    {
        const QSizeF banner(100, 1000);
        const QRectF placed = PreviewGeometry::place(tileAt(1, 1), banner, grid);
        QCOMPARE(placed.height(), grid.height());
        QCOMPARE(shapeOf(placed.size()), shapeOf(banner));
        QVERIFY(grid.contains(placed));
    }

    void aHalfScrolledTileStillPreviewsInsideTheGrid()
    {
        const QRectF tile = tileAt(2, 0).translated(0, -tileSize.height() / 2);
        const QRectF placed = PreviewGeometry::place(tile, tall, grid);
        QVERIFY(!placed.isEmpty());
        QVERIFY(grid.contains(placed));
    }

    void nothingIsPreviewedWithoutAnImageOrForATileOutOfSight()
    {
        QVERIFY(PreviewGeometry::place(tileAt(1, 1), QSizeF(), grid).isEmpty());
        QVERIFY(PreviewGeometry::place(tileAt(1, 1), QSizeF(0, 256), grid).isEmpty());
        QVERIFY(PreviewGeometry::place(tileAt(1, 1), square, QRectF()).isEmpty());
        QVERIFY(PreviewGeometry::place(tileAt(1, 5), square, grid).isEmpty());
    }

    void aSearchStartsOutSettled()
    {
        const SearchSettle settle;
        QVERIFY(settle.isSettled());
    }

    void aChangedQueryIsUnsettledUntilTypingPauses()
    {
        SearchSettle settle;
        QSignalSpy changes(&settle, &SearchSettle::settledChanged);

        settle.restart(80ms);
        QVERIFY(!settle.isSettled());
        QCOMPARE(changes.size(), 1);

        QTRY_VERIFY_WITH_TIMEOUT(settle.isSettled(), 1000);
        QCOMPARE(changes.size(), 2);
    }

    void typingOnStartsThePauseOver()
    {
        SearchSettle settle;
        QSignalSpy changes(&settle, &SearchSettle::settledChanged);

        settle.restart(150ms);
        QTest::qWait(100);
        settle.restart(150ms);
        QTest::qWait(100);
        QVERIFY(!settle.isSettled());
        QCOMPARE(changes.size(), 1);

        QTRY_VERIFY_WITH_TIMEOUT(settle.isSettled(), 1000);
    }

    void aSearchStillBeingFetchedIsNotSettled()
    {
        SearchSettle settle;
        settle.restart(40ms);
        settle.setBusy(true);
        QTest::qWait(120);
        QVERIFY(!settle.isSettled());

        settle.setBusy(false);
        QVERIFY(settle.isSettled());
    }

    void aFetchThatEndsWhileTypingContinuesDoesNotSettle()
    {
        SearchSettle settle;
        settle.setBusy(true);
        settle.restart(5s);
        settle.setBusy(false);
        QVERIFY(!settle.isSettled());
    }

    void noPauseSettlesAtOnce()
    {
        SearchSettle settle;
        settle.restart(5s);
        settle.restart(0ms);
        QVERIFY(settle.isSettled());
    }
};

QTEST_GUILESS_MAIN(PreviewTest)
#include "test_preview.moc"
