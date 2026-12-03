#pragma once

#include "mediaitem.h"

#include <QList>
#include <optional>

namespace MediaIndex
{
/** Kind for a file name, or nullopt when the extension is not a supported media type. */
std::optional<MediaKind> kindForFileName(const QString &fileName);

/** Recursively lists supported media under @p root, newest first. Hidden entries are skipped. */
QList<MediaItem> scanDirectory(const QString &root);
}
