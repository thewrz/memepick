#pragma once

#include "mediaitem.h"

#include <QCache>
#include <QImage>
#include <QMutex>
#include <QObject>

#include <functional>
#include <optional>

/**
 * In-memory thumbnails, so opening the picker paints from RAM instead of waiting on thumbnailers.
 *
 * Thumbnails come from KIO (stills, animations and videos alike, sharing the freedesktop disk
 * cache). find() may be called from any thread; everything else belongs to the GUI thread.
 */
class ThumbnailCache : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    /** Cache key for an item; changes when the file is modified, so a replaced file is re-thumbnailed. */
    static QString keyFor(const MediaItem &item);

    std::optional<QImage> find(const QString &key) const;
    /**
     * Loads thumbnails for every key not cached yet. @p finished always runs exactly once, after
     * every thumbnail that could be made is in the cache.
     */
    void load(const QStringList &keys, const std::function<void()> &finished = {});

private:
    mutable QMutex m_mutex;
    QCache<QString, QImage> m_images{96 * 1024};
};
