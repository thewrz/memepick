#pragma once

#include <QByteArray>
#include <QList>
#include <QString>

/** A starred item from any mode, with enough kept to show and paste it without its source model. */
struct Favorite {
    /** "media", "emoji" or "gif". */
    QString type;
    /** Unique within the type: a file path, an emoji, or a provider's GIF id. */
    QString id;
    QString caption;
    /** For media: "still", "animated" or "video". */
    QString kind = {};
    /** For GIFs: the preview image, the GIF's address, and its video's (empty if starred before videos were kept). */
    QString preview = {};
    QString link = {};
    QString video = {};

    bool operator==(const Favorite &) const = default;
};

namespace Favorites
{
bool contains(const QList<Favorite> &favorites, const QString &type, const QString &id);

/** @p favorites without @p favorite if it was starred, otherwise with it added at the front. */
QList<Favorite> toggled(const QList<Favorite> &favorites, const Favorite &favorite);

QByteArray toJson(const QList<Favorite> &favorites);
/** Entries without a type and id are dropped; anything that is not a favorites document yields an empty list. */
QList<Favorite> fromJson(const QByteArray &json);
}
