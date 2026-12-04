#include "giffetcher.h"

#include "networkfailure.h"

#include <QNetworkReply>
#include <QNetworkRequest>

GifFetcher::GifFetcher(const QString &directory, GifPaste::Limits limits, QObject *parent)
    : QObject(parent)
    , m_directory(directory)
    , m_limits(limits)
{
    GifPaste::clear(m_directory);
    m_deadline.setSingleShot(true);
    connect(&m_deadline, &QTimer::timeout, this, [this] {
        giveUp(tr("it took longer than %n second(s)", nullptr, int(std::chrono::ceil<std::chrono::seconds>(m_limits.time).count())));
    });
}

void GifFetcher::fetch(const QUrl &url, const QString &slug, GifPaste::Form form)
{
    cancel();
    QNetworkReply *reply = m_network.get(QNetworkRequest(url));
    m_reply = reply;
    m_deadline.start(m_limits.time);
    connect(reply, &QNetworkReply::downloadProgress, this, [this, reply](qint64 received, qint64 total) {
        // Checked as it arrives, so an oversized file is dropped without being held in memory.
        if (reply == m_reply && qMax(received, total) > m_limits.maxBytes) {
            giveUp(tr("it is larger than %1 MB").arg(m_limits.maxBytes / (1024 * 1024)));
        }
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, slug, form] {
        reply->deleteLater();
        // A download that was given up on was aborted on purpose; its outcome is of no interest.
        if (reply != m_reply) {
            return;
        }
        m_reply = nullptr;
        m_deadline.stop();
        finish(reply, slug, form);
    });
}

void GifFetcher::cancel()
{
    m_deadline.stop();
    if (QNetworkReply *abandoned = m_reply) {
        // Forget it before aborting: abort() reports "finished" synchronously.
        m_reply = nullptr;
        abandoned->abort();
    }
}

bool GifFetcher::isBusy() const
{
    return m_reply;
}

void GifFetcher::finish(QNetworkReply *reply, const QString &slug, GifPaste::Form form)
{
    if (reply->error() != QNetworkReply::NoError) {
        Q_EMIT failed(NetworkFailure::describe(reply));
        return;
    }
    const QByteArray bytes = reply->readAll();
    if (bytes.size() > m_limits.maxBytes) {
        Q_EMIT failed(tr("it is larger than %1 MB").arg(m_limits.maxBytes / (1024 * 1024)));
        return;
    }
    if (!GifPaste::matches(form, bytes)) {
        Q_EMIT failed(form == GifPaste::Form::Video ? tr("what came back is not a video") : tr("what came back is not a GIF"));
        return;
    }
    const auto path = GifPaste::store(m_directory, slug, form, bytes);
    if (!path) {
        Q_EMIT failed(tr("it could not be written to %1").arg(m_directory));
        return;
    }
    Q_EMIT fetched(*path);
}

void GifFetcher::giveUp(const QString &reason)
{
    cancel();
    Q_EMIT failed(reason);
}
