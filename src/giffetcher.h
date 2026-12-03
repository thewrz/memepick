#pragma once

#include "gifpaste.h"

#include <QNetworkAccessManager>
#include <QObject>
#include <QPointer>
#include <QTimer>

class QNetworkReply;

/**
 * Downloads one picked GIF at a time into a folder of its own, within a size and a time limit,
 * so it can be pasted as a file. Only the newest download is kept there. Which addresses are
 * worth fetching is the caller's decision (GifPaste::isFetchable).
 */
class GifFetcher : public QObject
{
    Q_OBJECT

public:
    /** Anything left in @p directory by an earlier run is removed. */
    explicit GifFetcher(const QString &directory, GifPaste::Limits limits = {}, QObject *parent = nullptr);

    /** Starts downloading @p url, giving up on any download still running. */
    void fetch(const QUrl &url, const QString &slug);
    /** Gives up on the running download, if any, without reporting anything. */
    void cancel();
    bool isBusy() const;

Q_SIGNALS:
    /** The GIF is at @p path until the next one replaces it. */
    void fetched(const QString &path);
    /** @p reason completes a sentence such as "The GIF could not be downloaded: …". */
    void failed(const QString &reason);

private:
    void finish(QNetworkReply *reply, const QString &slug);
    void giveUp(const QString &reason);

    QNetworkAccessManager m_network;
    QTimer m_deadline;
    QString m_directory;
    GifPaste::Limits m_limits;
    QPointer<QNetworkReply> m_reply;
};
