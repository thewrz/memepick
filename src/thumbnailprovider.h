#pragma once

#include <QQuickAsyncImageProvider>

class ThumbnailCache;

/** `image://thumb/<percent-encoded ThumbnailCache key>`, answered from the cache when possible. */
class ThumbnailProvider : public QQuickAsyncImageProvider
{
public:
    explicit ThumbnailProvider(ThumbnailCache *cache);

    QQuickImageResponse *requestImageResponse(const QString &id, const QSize &requestedSize) override;

private:
    ThumbnailCache *m_cache;
};
