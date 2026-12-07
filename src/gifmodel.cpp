#include "gifmodel.h"

#include "networkfailure.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QLoggingCategory>
#include <QNetworkReply>
#include <QNetworkRequest>

using namespace std::chrono_literals;

namespace
{
Q_LOGGING_CATEGORY(lcGif, "memepick.gif")

/** KLIPY's allowance for a test key. */
constexpr int requestsPerHour = 100;
constexpr auto budgetWindow = 1h;
/** How long an answer stands in for a fresh request. */
constexpr auto answerLifetime = 1h;

QString answerKey(const QString &query, int page)
{
    return QString::number(page) + QLatin1Char('\n') + query;
}
constexpr auto requestTimeout = 10s;
}

GifModel::GifModel(const QString &key, QObject *parent)
    : QAbstractListModel(parent)
    , m_key(key)
    , m_budget(requestsPerHour, budgetWindow)
{
    m_network.setTransferTimeout(requestTimeout);
    m_typingPause.setSingleShot(true);
    connect(&m_typingPause, &QTimer::timeout, this, &GifModel::refreshIfStale);
    connect(&m_typingPause, &QTimer::timeout, this, &GifModel::searchingChanged);
    connect(this, &GifModel::loadingChanged, this, &GifModel::searchingChanged);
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

void GifModel::loadMore()
{
    if (m_active && m_hasNext && !m_reply && m_shownQuery == m_query) {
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

bool GifModel::isSearching() const
{
    return m_typingPause.isActive() || (m_reply && m_requestedPage == 1);
}

QString GifModel::error() const
{
    return m_error;
}

int GifModel::requestsLeft() const
{
    return m_budget.remaining(QDateTime::currentDateTime());
}

int GifModel::requestLimit() const
{
    return m_budget.limit();
}

void GifModel::setKey(const QString &key)
{
    if (key == m_key) {
        return;
    }
    m_key = key;
    m_answered = false;
    m_answers.clear();
    Q_EMIT configuredChanged();
    refreshIfStale();
}

void GifModel::setContentFilter(Klipy::ContentFilter filter)
{
    if (filter == m_contentFilter) {
        return;
    }
    m_contentFilter = filter;
    // Remembered answers were filtered at the old level and would keep showing it for an hour.
    m_answered = false;
    m_answers.clear();
    refreshIfStale();
}

void GifModel::setQuery(const QString &query)
{
    m_query = Klipy::effectiveQuery(query);
    if (m_active) {
        m_typingPause.start(Klipy::typingPause(m_query));
        Q_EMIT searchingChanged();
    }
}

void GifModel::setActive(bool active)
{
    m_active = active;
    if (active) {
        // Time has passed since the overlay was last open; the allowance may have refilled.
        Q_EMIT budgetChanged();
        refreshIfStale();
    } else {
        m_typingPause.stop();
        Q_EMIT searchingChanged();
    }
}

std::optional<GifResult> GifModel::itemAt(int row) const
{
    return row >= 0 && row < m_results.size() ? std::optional<GifResult>(m_results.at(row)) : std::nullopt;
}

void GifModel::registerShare(const QString &slug, const QString &query)
{
    // Courtesy reporting never takes the last of the allowance from an actual search.
    if (!isConfigured() || requestsLeft() <= 1 || !spendRequest()) {
        return;
    }
    QNetworkRequest request(Klipy::shareUrl(m_key, slug));
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    const QByteArray body = QJsonDocument(QJsonObject{{QStringLiteral("q"), query}}).toJson(QJsonDocument::Compact);
    QNetworkReply *reply = m_network.post(request, body);
    connect(reply, &QNetworkReply::finished, reply, [reply] {
        if (reply->error() != QNetworkReply::NoError) {
            qCWarning(lcGif).noquote() << "share was not registered:" << NetworkFailure::describe(reply);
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
    if (QNetworkReply *superseded = m_reply) {
        // Forget it before aborting: abort() reports "finished" synchronously, and by then the
        // reply must no longer look like the current one.
        m_reply = nullptr;
        superseded->abort();
        Q_EMIT loadingChanged();
    }
    const QString query = m_query;
    const Answer *known = m_answers.object(answerKey(query, page));
    if (known && known->received.secsTo(QDateTime::currentDateTime()) < std::chrono::seconds(answerLifetime).count()) {
        show(known->page, query, page);
        return;
    }
    if (!spendRequest()) {
        const auto wait = std::chrono::ceil<std::chrono::minutes>(m_budget.untilAvailable(QDateTime::currentDateTime()));
        setError(tr("The hourly KLIPY allowance is used up. Next request in about %n minute(s).", nullptr, int(wait.count())));
        return;
    }

    QNetworkReply *reply = m_network.get(QNetworkRequest(Klipy::requestUrl(m_key, query, page, m_contentFilter)));
    m_reply = reply;
    m_requestedPage = page;
    Q_EMIT loadingChanged();
    connect(reply, &QNetworkReply::finished, this, [this, reply, page, query] {
        reply->deleteLater();
        // A superseded request was aborted on purpose; its outcome is of no interest.
        if (reply != m_reply) {
            return;
        }
        m_reply = nullptr;
        finish(reply, query, page);
        Q_EMIT loadingChanged();
    });
}

bool GifModel::spendRequest()
{
    const bool spent = m_budget.spend(QDateTime::currentDateTime());
    if (spent) {
        Q_EMIT budgetChanged();
    }
    return spent;
}

void GifModel::finish(QNetworkReply *reply, const QString &query, int page)
{
    const QByteArray body = reply->readAll();
    // KLIPY answers errors with a JSON body too, so prefer its message over the HTTP-level one.
    const Klipy::Page parsed = Klipy::parse(body);
    if (!parsed.error.isEmpty()) {
        setError(body.isEmpty() ? NetworkFailure::describe(reply) : parsed.error);
        return;
    }
    m_answers.insert(answerKey(query, page), new Answer{parsed, QDateTime::currentDateTime()});
    show(parsed, query, page);
}

void GifModel::show(const Klipy::Page &answer, const QString &query, int page)
{
    setError(QString());
    m_shownQuery = query;
    m_answered = true;
    m_hasNext = answer.hasNext;
    m_page = page;
    if (page == 1) {
        beginResetModel();
        m_results = answer.results;
        endResetModel();
    } else if (!answer.results.isEmpty()) {
        beginInsertRows({}, m_results.size(), m_results.size() + answer.results.size() - 1);
        m_results.append(answer.results);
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
