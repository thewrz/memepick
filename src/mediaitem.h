#pragma once

#include <QDateTime>
#include <QString>

/** How a file is previewed and what goes on the clipboard for it. */
enum class MediaKind {
    Still,
    Animated,
    Video,
};

struct MediaItem {
    QString path;
    /** Path relative to the scanned root, without extension; this is what the query matches. */
    QString name;
    MediaKind kind = MediaKind::Still;
    QDateTime modified;
};
