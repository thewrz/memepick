#include "thumbnailprovider.h"

#include "thumbnailcache.h"

#include <QUrl>

namespace
{
class ThumbnailResponse : public QQuickImageResponse
{
public:
    ThumbnailResponse(ThumbnailCache *cache, const QString &key)
    {
        if (const auto cached = cache->find(key)) {
            m_image = *cached;
            // Queued: Qt only starts listening for finished() after this constructor returns.
            QMetaObject::invokeMethod(this, &QQuickImageResponse::finished, Qt::QueuedConnection);
            return;
        }
        // The cache loads on the GUI thread; this constructor runs on the image loader thread.
        // Qt keeps the response alive until finished() is emitted, so capturing `this` is safe.
        QMetaObject::invokeMethod(cache, [this, cache, key] {
            cache->request(key, [this, cache, key] {
                m_image = cache->find(key).value_or(QImage());
                Q_EMIT finished();
            });
        });
    }

    QQuickTextureFactory *textureFactory() const override
    {
        return QQuickTextureFactory::textureFactoryForImage(m_image);
    }

    QString errorString() const override
    {
        return m_image.isNull() ? QStringLiteral("No thumbnail available") : QString();
    }

private:
    QImage m_image;
};
}

ThumbnailProvider::ThumbnailProvider(ThumbnailCache *cache)
    : m_cache(cache)
{
}

QQuickImageResponse *ThumbnailProvider::requestImageResponse(const QString &id, const QSize &)
{
    return new ThumbnailResponse(m_cache, QUrl::fromPercentEncoding(id.toUtf8()));
}
