#include "thumbnailcache.h"

#include <KFileItem>
#include <KIO/PreviewJob>

#include <QGuiApplication>
#include <QHash>
#include <QImageReader>
#include <QPixmap>
#include <QUrl>
#include <QtConcurrentRun>

#ifdef __GLIBC__
#include <malloc.h>
#endif

namespace
{
/** Logical size of the box KIO fits a thumbnail into: a little over one tile, so a cropped fill stays sharp. */
constexpr int thumbnailBox = 256;
constexpr QLatin1Char keySeparator('?');

/** Decodes by content rather than by extension, scaled to fit @p box. Null when it is not an image. */
QImage decodeScaled(const QString &path, const QSize &box)
{
    QImageReader reader(path);
    reader.setDecideFormatFromContent(true);
    reader.setAutoTransform(true);
    const QSize full = reader.size();
    if (full.isValid()) {
        reader.setScaledSize(full.scaled(box, Qt::KeepAspectRatio));
    }
    return reader.read();
}

QString pathOf(const QString &key)
{
    return key.left(key.lastIndexOf(keySeparator));
}
}

ThumbnailCache::ThumbnailCache(QObject *parent)
    : QObject(parent)
{
    // Full-size decodes are memory hungry; a couple at a time keeps the peak (and what the
    // allocator holds on to afterwards) small.
    m_decoders.setMaxThreadCount(2);
}

QString ThumbnailCache::keyFor(const MediaItem &item)
{
    return item.path + keySeparator + QString::number(item.modified.toMSecsSinceEpoch());
}

std::optional<QImage> ThumbnailCache::find(const QString &key) const
{
    const QMutexLocker locker(&m_mutex);
    const QImage *image = m_images.object(key);
    return image ? std::optional<QImage>(*image) : std::nullopt;
}

void ThumbnailCache::warm(const QStringList &keys)
{
    QStringList missing;
    for (const QString &key : keys) {
        if (!find(key) && !m_pending.contains(key)) {
            missing.append(key);
        }
    }
    startJob(missing);
}

void ThumbnailCache::request(const QString &key, const std::function<void()> &done)
{
    if (find(key)) {
        done();
        return;
    }
    if (!m_pending.contains(key)) {
        startJob({key});
    }
    m_pending[key].append(done);
}

void ThumbnailCache::startJob(const QStringList &keys)
{
    if (keys.isEmpty()) {
        return;
    }
    KFileItemList files;
    QHash<QUrl, QString> keyByUrl;
    for (const QString &key : keys) {
        const QUrl url = QUrl::fromLocalFile(pathOf(key));
        keyByUrl.insert(url, key);
        files.append(KFileItem(url));
        m_pending.insert(key, {});
    }

    const QStringList plugins = KIO::PreviewJob::availablePlugins();
    const QSize box = QSize(thumbnailBox, thumbnailBox) * qGuiApp->devicePixelRatio();
    KIO::PreviewJob *job = KIO::filePreview(files, box, &plugins);
    job->setIgnoreMaximumSize(true);
    connect(job, &KIO::PreviewJob::gotPreview, this, [this, keyByUrl](const KFileItem &file, const QPixmap &preview) {
        const QString key = keyByUrl.value(file.url());
        store(key, preview.toImage());
        settle(key);
    });
    connect(job, &KIO::PreviewJob::failed, this, [this, keyByUrl, box](const KFileItem &file) {
        decodeOurselves(keyByUrl.value(file.url()), box);
    });
    // Whatever the job never reported on (it was killed, say) must not leave waiters hanging.
    connect(job, &KJob::result, this, [this, keys] {
        for (const QString &key : keys) {
            if (!m_decoding.contains(key)) {
                settle(key);
            }
        }
    });
}

void ThumbnailCache::store(const QString &key, const QImage &image)
{
    const QMutexLocker locker(&m_mutex);
    // QCache costs are ints, so count kibibytes rather than bytes.
    m_images.insert(key, new QImage(image), qMax(1, int(image.sizeInBytes() / 1024)));
}

void ThumbnailCache::decodeOurselves(const QString &key, const QSize &box)
{
    m_decoding.insert(key);
    QtConcurrent::run(&m_decoders, decodeScaled, pathOf(key), box).then(this, [this, key](const QImage &image) {
        if (!image.isNull()) {
            store(key, image);
        }
        m_decoding.remove(key);
        settle(key);
    });
}

void ThumbnailCache::settle(const QString &key)
{
    const auto waiting = m_pending.take(key);
    for (const auto &done : waiting) {
        done();
    }
#ifdef __GLIBC__
    if (m_pending.isEmpty()) {
        // A warm-up decodes hundreds of megabytes in passing; hand the freed pages back to the
        // system instead of carrying them for the life of the service.
        malloc_trim(0);
    }
#endif
}
