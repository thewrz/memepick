#pragma once

#include "klipy.h"

#include <QAbstractListModel>
#include <QNetworkAccessManager>
#include <QPointer>
#include <QTimer>
#include <optional>

class QNetworkReply;

/**
 * Online GIF search results. Only talks to the network while the GIF mode is showing, waits for
 * typing to pause before searching, and loads further pages as the grid scrolls.
 */
class GifModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(bool configured READ isConfigured NOTIFY configuredChanged)
    Q_PROPERTY(bool loading READ isLoading NOTIFY loadingChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)

public:
    enum Role {
        NameRole = Qt::UserRole + 1,
        CaptionRole,
        KindRole,
        PathRole,
        ThumbnailRole,
        PlayRole,
        SlugRole,
    };

    explicit GifModel(const QString &key, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    bool canFetchMore(const QModelIndex &parent) const override;
    void fetchMore(const QModelIndex &parent) override;

    bool isConfigured() const;
    bool isLoading() const;
    QString error() const;

    void setKey(const QString &key);
    void setQuery(const QString &query);
    /** Whether the GIF mode is on screen; nothing is requested while it is not. */
    void setActive(bool active);
    std::optional<GifResult> itemAt(int row) const;
    /** Tells the provider a GIF was sent. Best effort: a failure is logged, never shown. */
    void registerShare(const QString &slug, const QString &query);

Q_SIGNALS:
    void configuredChanged();
    void loadingChanged();
    void errorChanged();

private:
    void refreshIfStale();
    void request(int page);
    void finish(QNetworkReply *reply, int page);
    void setError(const QString &error);

    QNetworkAccessManager m_network;
    QTimer m_typingPause;
    QString m_key;
    QString m_query;
    /** The query the current results answer, once there has been a response at all. */
    QString m_shownQuery;
    bool m_answered = false;
    bool m_active = false;
    bool m_hasNext = false;
    int m_page = 0;
    QString m_error;
    QPointer<QNetworkReply> m_reply;
    QList<GifResult> m_results;
};
