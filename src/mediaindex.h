#pragma once

#include "mediaitem.h"

#include <QList>
#include <optional>

namespace MediaIndex
{
/** Kind for a file name, or nullopt when the extension is not a supported media type. */
std::optional<MediaKind> kindForFileName(const QString &fileName);

/** "still", "animated" or "video": how a kind is spelled in QML and in stored favorites. */
QString kindName(MediaKind kind);
/** The inverse of kindName(); an unknown name is a still. */
MediaKind kindFromName(const QString &name);

/**
 * Recursively lists supported media under @p root, newest first. Hidden entries are skipped.
 * Files unchanged since @p previous (an earlier scan) are not opened again.
 */
QList<MediaItem> scanDirectory(const QString &root, const QList<MediaItem> &previous = {});

/** scanDirectory() over several roots as one list, newest first; a file reachable twice is listed once. */
QList<MediaItem> scanDirectories(const QStringList &roots, const QList<MediaItem> &previous = {});

/** The line shown under a tile: the comment, or the bare file name without one, then the tags as hashtags. */
QString caption(const MediaItem &item);

/** What a query is matched against: the name, then tags and comment. */
QString searchText(const MediaItem &item);
}
