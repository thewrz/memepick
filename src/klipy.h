#pragma once

#include <QList>
#include <QString>
#include <QStringList>
#include <QUrl>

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
    /** The full-size GIF; this URL is what gets pasted. */
    QUrl link;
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

/** Search for @p query, or what is trending when it is empty. Pages start at 1. */
QUrl requestUrl(const QString &key, const QString &query, int page);
/** Where a POST tells KLIPY that a GIF was sent, as their integration guide asks. */
QUrl shareUrl(const QString &key, const QString &slug);

Page parse(const QByteArray &json);

/** The title (or the slug without one), then the tags as hashtags. */
QString caption(const GifResult &gif);
}
