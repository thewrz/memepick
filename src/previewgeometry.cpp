#include "previewgeometry.h"

#include <algorithm>

QRectF PreviewGeometry::place(const QRectF &tile, const QSizeF &source, const QRectF &bounds)
{
    if (source.isEmpty() || tile.isEmpty() || !tile.intersects(bounds)) {
        return {};
    }
    QSizeF size = source.scaled(tile.size(), Qt::KeepAspectRatioByExpanding) * zoom;
    if (size.width() > bounds.width() || size.height() > bounds.height()) {
        size = source.scaled(bounds.size(), Qt::KeepAspectRatio);
    }
    QRectF placed(QPointF(), size);
    placed.moveCenter(tile.center());
    placed.moveLeft(std::clamp(placed.left(), bounds.left(), bounds.right() - size.width()));
    placed.moveTop(std::clamp(placed.top(), bounds.top(), bounds.bottom() - size.height()));
    return placed;
}
