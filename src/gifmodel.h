#pragma once

#include "klipy.h"
#include "requestbudget.h"

#include <QAbstractListModel>
#include <QCache>
#include <QNetworkAccessManager>
#include <QPointer>
#include <QTimer>
#include <optional>

class QNetworkReply;

/**
 * Online GIF search results, frugal with a rate-limited key: it only talks to the network while
 * the GIF mode is showing, waits for typing to pause, remembers answers for an hour, and counts
 * its own requests so it stops at the limit instead of being refused.
 */
class GifModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(bool configured READ isConfigured NOTIFY configuredChanged)
    Q_PROPERTY(bool loading READ isLoading NOTIFY loadingChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    /** Requests left in the current hour, and the hourly allowance. */
    Q_PROPERTY(int requestsLeft READ requestsLeft NOTIFY budgetChanged)
    Q_PROPERTY(int requestLimit READ requestLimit CONSTANT)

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

    bool isConfigured() const;
    bool isLoading() const;
    /** Results for the typed query are still on their way: typing has not paused yet, or its first page is being fetched. */
    bool isSearching() const;
    QString error() const;
    int requestsLeft() const;
    int requestLimit() const;

    void setKey(const QString &key);
    /** The filter level searches ask for. Changing it forgets every remembered answer. */
    void setContentFilter(Klipy::ContentFilter filter);
    void setQuery(const QString &query);
    /** Whether the GIF mode is on screen; nothing is requested while it is not. */
    void setActive(bool active);
    std::optional<GifResult> itemAt(int row) const;
    /**
     * Loads the next page of the current results, if there is one. Called by the grid when the
     * user actually scrolls to the end: Qt's own fetchMore() fires as soon as a view is created,
     * which would spend a second request on every search.
     */
    Q_INVOKABLE void loadMore();
    /** Tells the provider a GIF was sent. Best effort: a failure is logged, never shown. */
    void registerShare(const QString &slug, const QString &query);

Q_SIGNALS:
    void configuredChanged();
    void loadingChanged();
    void searchingChanged();
    void errorChanged();
    void budgetChanged();

private:
    void refreshIfStale();
    void request(int page);
    void finish(QNetworkReply *reply, const QString &query, int page);
    void show(const Klipy::Page &answer, const QString &query, int page);
    bool spendRequest();
    void setError(const QString &error);

    QNetworkAccessManager m_network;
    QTimer m_typingPause;
    QString m_key;
    Klipy::ContentFilter m_contentFilter = Klipy::ContentFilter::ServiceDefault;
    QString m_query;
    /** The query the current results answer, once there has been a response at all. */
    QString m_shownQuery;
    bool m_answered = false;
    bool m_active = false;
    bool m_hasNext = false;
    int m_page = 0;
    /** The page the request under way asked for. */
    int m_requestedPage = 0;
    QString m_error;
    QPointer<QNetworkReply> m_reply;
    QList<GifResult> m_results;

    struct Answer {
        Klipy::Page page;
        QDateTime received;
    };
    /** Recent answers by query and page, so repeating a search costs no request. In memory only. */
    QCache<QString, Answer> m_answers{200};
    RequestBudget m_budget;
};
