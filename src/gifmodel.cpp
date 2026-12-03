#include "gifmodel.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QLoggingCategory>
#include <QNetworkReply>
#include <QNetworkRequest>

using namespace std::chrono_literals;

namespace
{
Q_LOGGING_CATEGORY(lcGif, "memepick.gif")

/** Long enough that a word typed at normal speed is one request, not one per letter. */
constexpr auto typingPause = 350ms;
constexpr auto requestTimeout = 10s;

/**
 * What went wrong with a request, for logs and the UI. Never QNetworkReply::errorString(): it
 * quotes the request URL, and KLIPY's URLs carry the API key in their path.
 */
QString describeFailure(const QNetworkReply *reply)
{
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (status != 0) {
        return QStringLiteral("HTTP %1").arg(status);
    }
    return reply->error() == QNetworkReply::OperationCanceledError ? QStringLiteral("the request timed out")
                                                                   : QStringLiteral("network error %1").arg(int(reply->error()));
}
}

GifModel::GifModel(const QString &key, QObject *parent)
    : QAbstractListModel(parent)
    , m_key(key)
{
    m_network.setTransferTimeout(requestTimeout);
    m_typingPause.setSingleShot(true);
    m_typingPause.setInterval(typingPause);
    connect(&m_typingPause, &QTimer::timeout, this, &GifModel::refreshIfStale);
}

int GifModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_results.size();
}

QVariant GifModel::data(const QModelIndex &index, int role) const
{
    const auto gif = itemAt(index.row());
    if (!gif) {
        return {};
    }
    switch (role) {
    case NameRole:
    case CaptionRole:
        return Klipy::caption(*gif);
    case KindRole:
        return QStringLiteral("animated");
    case ThumbnailRole:
        return gif->still.toString();
    case PlayRole:
        return gif->animated;
    case SlugRole:
        return gif->slug;
    case PathRole:
    default:
        return QString();
    }
}

QHash<int, QByteArray> GifModel::roleNames() const
{
    return {{NameRole, "name"},           {CaptionRole, "caption"}, {KindRole, "kind"}, {PathRole, "path"},
            {ThumbnailRole, "thumbnail"}, {PlayRole, "play"},       {SlugRole, "slug"}};
}

bool GifModel::canFetchMore(const QModelIndex &parent) const
{
    return !parent.isValid() && m_active && m_hasNext && !m_reply;
}

void GifModel::fetchMore(const QModelIndex &parent)
{
    if (canFetchMore(parent)) {
        request(m_page + 1);
    }
}

bool GifModel::isConfigured() const
{
    return !m_key.isEmpty();
}

bool GifModel::isLoading() const
{
    return m_reply;
}

QString GifModel::error() const
{
    return m_error;
}

void GifModel::setKey(const QString &key)
{
    if (key == m_key) {
        return;
    }
    m_key = key;
    m_answered = false;
    Q_EMIT configuredChanged();
    refreshIfStale();
}

void GifModel::setQuery(const QString &query)
{
    m_query = query.trimmed();
    if (m_active) {
        m_typingPause.start();
    }
}

void GifModel::setActive(bool active)
{
    m_active = active;
    if (active) {
        refreshIfStale();
    } else {
        m_typingPause.stop();
    }
}

std::optional<GifResult> GifModel::itemAt(int row) const
{
    return row >= 0 && row < m_results.size() ? std::optional<GifResult>(m_results.at(row)) : std::nullopt;
}

void GifModel::registerShare(const QString &slug, const QString &query)
{
    if (!isConfigured()) {
        return;
    }
    QNetworkRequest request(Klipy::shareUrl(m_key, slug));
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    const QByteArray body = QJsonDocument(QJsonObject{{QStringLiteral("q"), query}}).toJson(QJsonDocument::Compact);
    QNetworkReply *reply = m_network.post(request, body);
    connect(reply, &QNetworkReply::finished, reply, [reply] {
        if (reply->error() != QNetworkReply::NoError) {
            qCWarning(lcGif).noquote() << "share was not registered:" << describeFailure(reply);
        }
        reply->deleteLater();
    });
}

void GifModel::refreshIfStale()
{
    if (m_active && isConfigured() && (!m_answered || m_shownQuery != m_query)) {
        request(1);
    }
}

void GifModel::request(int page)
{
    if (m_reply) {
        m_reply->abort();
    }
    const QString query = m_query;
    QNetworkReply *reply = m_network.get(QNetworkRequest(Klipy::requestUrl(m_key, query, page)));
    m_reply = reply;
    Q_EMIT loadingChanged();
    connect(reply, &QNetworkReply::finished, this, [this, reply, page, query] {
        reply->deleteLater();
        // A superseded request was aborted on purpose; its outcome is of no interest.
        if (reply != m_reply) {
            return;
        }
        m_reply = nullptr;
        m_shownQuery = query;
        m_answered = true;
        finish(reply, page);
        Q_EMIT loadingChanged();
    });
}

void GifModel::finish(QNetworkReply *reply, int page)
{
    const QByteArray body = reply->readAll();
    // KLIPY answers errors with a JSON body too, so prefer its message over the HTTP-level one.
    const Klipy::Page parsed = Klipy::parse(body);
    if (!parsed.error.isEmpty()) {
        setError(body.isEmpty() ? describeFailure(reply) : parsed.error);
        return;
    }
    setError(QString());
    m_hasNext = parsed.hasNext;
    m_page = page;
    if (page == 1) {
        beginResetModel();
        m_results = parsed.results;
        endResetModel();
    } else if (!parsed.results.isEmpty()) {
        beginInsertRows({}, m_results.size(), m_results.size() + parsed.results.size() - 1);
        m_results.append(parsed.results);
        endInsertRows();
    }
}

void GifModel::setError(const QString &error)
{
    if (error == m_error) {
        return;
    }
    m_error = error;
    Q_EMIT errorChanged();
}
