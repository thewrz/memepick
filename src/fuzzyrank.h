#pragma once

#include "mediaitem.h"

#include <QList>

namespace FuzzyRank
{
/**
 * Items whose name fuzzy-matches every whitespace-separated word of @p query, best match first.
 * An empty query returns @p items unchanged.
 */
QList<MediaItem> rank(const QList<MediaItem> &items, const QString &query);
}
