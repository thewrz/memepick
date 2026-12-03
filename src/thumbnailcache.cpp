#include "thumbnailcache.h"

#include <KFileItem>
#include <KIO/PreviewJob>

#include <QGuiApplication>
#include <QHash>
#include <QPixmap>
#include <QUrl>

namespace
{
/** Logical size of the box KIO fits a thumbnail into: a little over one tile, so a cropped fill stays sharp. */
constexpr int thumbnailBox = 256;
constexpr QLatin1Char keySeparator('?');

QString pathOf(const QString &key)
{
    return key.left(key.lastIndexOf(keySeparator));
}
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

void ThumbnailCache::load(const QStringList &keys, const std::function<void()> &finished)
{
    KFileItemList files;
    QHash<QUrl, QString> keyByUrl;
    for (const QString &key : keys) {
        if (find(key)) {
            continue;
        }
        const QUrl url = QUrl::fromLocalFile(pathOf(key));
        keyByUrl.insert(url, key);
        files.append(KFileItem(url));
    }
    if (files.isEmpty()) {
        if (finished) {
            finished();
        }
        return;
    }

    const QStringList plugins = KIO::PreviewJob::availablePlugins();
    KIO::PreviewJob *job = KIO::filePreview(files, QSize(thumbnailBox, thumbnailBox) * qGuiApp->devicePixelRatio(), &plugins);
    job->setIgnoreMaximumSize(true);
    connect(job, &KIO::PreviewJob::gotPreview, this, [this, keyByUrl](const KFileItem &file, const QPixmap &preview) {
        const QImage image = preview.toImage();
        const QMutexLocker locker(&m_mutex);
        // QCache costs are ints, so count kibibytes rather than bytes.
        m_images.insert(keyByUrl.value(file.url()), new QImage(image), qMax(1, int(image.sizeInBytes() / 1024)));
    });
    if (finished) {
        connect(job, &KJob::result, this, finished);
    }
}
