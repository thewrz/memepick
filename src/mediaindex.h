#pragma once

#include "mediaitem.h"

#include <QList>
#include <optional>

namespace MediaIndex
{
/** Kind for a file name, or nullopt when the extension is not a supported media type. */
std::optional<MediaKind> kindForFileName(const QString &fileName);

/**
 * Recursively lists supported media under @p root, newest first. Hidden entries are skipped.
 * Files unchanged since @p previous (an earlier scan) are not opened again.
 */
QList<MediaItem> scanDirectory(const QString &root, const QList<MediaItem> &previous = {});

/** The line shown under a tile: the comment, or the bare file name without one, then the tags as hashtags. */
QString caption(const MediaItem &item);

/** What a query is matched against: the name, then tags and comment. */
QString searchText(const MediaItem &item);
}
