#pragma once

#include <QList>
#include <QString>
#include <QStringList>
#include <QUrl>

#include <chrono>

/** One GIF from a search, reduced to what the picker shows and pastes. */
struct GifResult {
    /** KLIPY's slug: unique, and what their share endpoint is keyed on. */
    QString slug;
    QString title;
    QStringList tags;
    /** A small still frame for the grid. */
    QUrl still;
    /** A small animation, played while the tile is selected. */
    QUrl animated;
    /** The full-size GIF; this is what gets pasted, as a file or as this URL. */
    QUrl link;
    /** The same animation as an MP4, for apps that only keep motion in videos. May be missing. */
    QUrl video;
};

/** Request building and response parsing for the KLIPY GIF API (https://docs.klipy.com). */
namespace Klipy
{
struct Page {
    QList<GifResult> results;
    bool hasNext = false;
    /** Set when the service refused the request, e.g. an invalid key. */
    QString error;
};

/**
 * The query actually sent for what the user typed: trimmed and lower-cased so equivalent input
 * shares one cached answer, and empty (meaning trending) below two characters, where a search
 * would spend a request on noise.
 */
QString effectiveQuery(const QString &typed);

/**
 * How long typing must pause before @p query (an effectiveQuery()) is searched. Two- and
 * three-letter queries wait longer: they are usually the start of a word still being typed.
 */
std::chrono::milliseconds typingPause(const QString &query);

/**
 * KLIPY's content_filter levels that memepick uses. Left out, the service applies its own default
 * level, which already hides adult results; Off lifts that filter entirely.
 */
enum class ContentFilter {
    ServiceDefault,
    Off,
};

/** Search for @p query, or what is trending when it is empty. Pages start at 1. */
QUrl requestUrl(const QString &key, const QString &query, int page, ContentFilter filter = ContentFilter::ServiceDefault);
/** Where a POST tells KLIPY that a GIF was sent, as their integration guide asks. */
QUrl shareUrl(const QString &key, const QString &slug);

Page parse(const QByteArray &json);

/** The title (or the slug without one), then the tags as hashtags. */
QString caption(const GifResult &gif);
}
