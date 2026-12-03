#pragma once

#include <QDateTime>
#include <QString>
#include <QStringList>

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
    /** The user's comment and tags on the file (extended attributes, as edited in Dolphin). */
    QString comment = {};
    QStringList tags = {};
};
