#pragma once

#include "mediaitem.h"

#include <QCache>
#include <QHash>
#include <QImage>
#include <QMutex>
#include <QObject>
#include <QSet>
#include <QThreadPool>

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
    explicit ThumbnailCache(QObject *parent = nullptr);

    /** Cache key for an item; changes when the file is modified, so a replaced file is re-thumbnailed. */
    static QString keyFor(const MediaItem &item);

    std::optional<QImage> find(const QString &key) const;
    /** Starts loading every key that is neither cached nor already on its way. */
    void warm(const QStringList &keys);
    /**
     * Runs @p done exactly once, as soon as @p key has been loaded or has failed; find() tells
     * which. A key that is already being loaded is waited for, not loaded twice.
     */
    void request(const QString &key, const std::function<void()> &done);

private:
    void startJob(const QStringList &keys);
    void store(const QString &key, const QImage &image);
    /** For files KIO's thumbnailers reject, typically images whose extension lies about their format. */
    void decodeOurselves(const QString &key, const QSize &box);
    void settle(const QString &key);

    /** Keys being loaded, each with the callbacks waiting on it. */
    QHash<QString, QList<std::function<void()>>> m_pending;
    QSet<QString> m_decoding;
    QThreadPool m_decoders;
    mutable QMutex m_mutex;
    QCache<QString, QImage> m_images{96 * 1024};
};
