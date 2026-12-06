#pragma once

#include <QRectF>
#include <QSizeF>

/** Where the uncropped preview of the selected tile goes. */
namespace PreviewGeometry
{
/** How much larger the preview is than the image scaled to just cover its tile. */
inline constexpr qreal zoom = 1.5;

/**
 * The rectangle an image of @p source size is previewed in for the tile at @p tile. It has the
 * image's own shape, is centred on the tile and pushed back inside @p bounds, so a tile in a
 * corner grows away from the corner and one in the middle grows evenly. A preview larger than
 * @p bounds shrinks to fit, keeping its shape. Empty when there is no image size or the tile is
 * out of sight.
 */
QRectF place(const QRectF &tile, const QSizeF &source, const QRectF &bounds);
}
