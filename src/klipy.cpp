#include "klipy.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUrlQuery>

namespace
{
const QString apiRoot = QStringLiteral("https://api.klipy.com/api/v1/");
/** The API maximum: a request costs the same whatever it returns, so ask for the most. */
constexpr int perPage = 50;
constexpr qsizetype shortestSearch = 2;

/** The first rendition that exists, trying @p sizes in order: results do not always carry every size. */
QUrl rendition(const QJsonObject &file, const QStringList &sizes, const QString &format)
{
    for (const QString &size : sizes) {
        const QString url = file.value(size).toObject().value(format).toObject().value(QStringLiteral("url")).toString();
        if (!url.isEmpty()) {
            return QUrl(url);
        }
    }
    return {};
}

GifResult toResult(const QJsonObject &item)
{
    const QJsonObject file = item.value(QStringLiteral("file")).toObject();
    const QStringList smallFirst{QStringLiteral("sm"), QStringLiteral("md"), QStringLiteral("xs"), QStringLiteral("hd")};
    const QStringList largeFirst{QStringLiteral("hd"), QStringLiteral("md"), QStringLiteral("sm"), QStringLiteral("xs")};
    QStringList tags;
    for (const QJsonValue &tag : item.value(QStringLiteral("tags")).toArray()) {
        tags.append(tag.toString());
    }
    return {
        item.value(QStringLiteral("slug")).toString(),
        item.value(QStringLiteral("title")).toString(),
        tags,
        rendition(file, smallFirst, QStringLiteral("jpg")),
        rendition(file, smallFirst, QStringLiteral("webp")),
        rendition(file, largeFirst, QStringLiteral("gif")),
        rendition(file, largeFirst, QStringLiteral("mp4")),
    };
}
}

QString Klipy::effectiveQuery(const QString &typed)
{
    const QString query = typed.trimmed().toLower();
    return query.size() < shortestSearch ? QString() : query;
}

std::chrono::milliseconds Klipy::typingPause(const QString &query)
{
    using namespace std::chrono_literals;
    constexpr qsizetype longestShortQuery = 3;
    return !query.isEmpty() && query.size() <= longestShortQuery ? 1200ms : 500ms;
}

QUrl Klipy::requestUrl(const QString &key, const QString &query, int page, ContentFilter filter)
{
    const QString trimmed = query.trimmed();
    QUrl url(apiRoot + QString::fromLatin1(QUrl::toPercentEncoding(key)) + (trimmed.isEmpty() ? QStringLiteral("/gifs/trending") : QStringLiteral("/gifs/search")));
    QUrlQuery parameters;
    if (!trimmed.isEmpty()) {
        parameters.addQueryItem(QStringLiteral("q"), QString::fromLatin1(QUrl::toPercentEncoding(trimmed)));
    }
    parameters.addQueryItem(QStringLiteral("page"), QString::number(page));
    parameters.addQueryItem(QStringLiteral("per_page"), QString::number(perPage));
    if (filter == ContentFilter::Off) {
        parameters.addQueryItem(QStringLiteral("content_filter"), QStringLiteral("off"));
    }
    url.setQuery(parameters);
    return url;
}

QUrl Klipy::shareUrl(const QString &key, const QString &slug)
{
    return QUrl(apiRoot + QString::fromLatin1(QUrl::toPercentEncoding(key)) + QStringLiteral("/gifs/share/") + QString::fromLatin1(QUrl::toPercentEncoding(slug)));
}

Klipy::Page Klipy::parse(const QByteArray &json)
{
    const QJsonObject root = QJsonDocument::fromJson(json).object();
    if (!root.value(QStringLiteral("result")).toBool()) {
        const QJsonArray messages = root.value(QStringLiteral("errors")).toObject().value(QStringLiteral("message")).toArray();
        return {{}, false, messages.isEmpty() ? QStringLiteral("Unexpected response from KLIPY") : messages.first().toString()};
    }

    Page page;
    const QJsonObject data = root.value(QStringLiteral("data")).toObject();
    page.hasNext = data.value(QStringLiteral("has_next")).toBool();
    for (const QJsonValue &entry : data.value(QStringLiteral("data")).toArray()) {
        const GifResult gif = toResult(entry.toObject());
        // Without a slug or a link there is nothing to identify or paste.
        if (!gif.slug.isEmpty() && gif.link.isValid()) {
            page.results.append(gif);
        }
    }
    return page;
}

QString Klipy::caption(const GifResult &gif)
{
    QStringList parts{gif.title.isEmpty() ? gif.slug : gif.title};
    for (const QString &tag : gif.tags) {
        parts.append(QLatin1Char('#') + tag);
    }
    return parts.join(QLatin1Char(' '));
}
