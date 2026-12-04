#include "favorites.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>

namespace
{
bool sameItem(const Favorite &favorite, const QString &type, const QString &id)
{
    return favorite.type == type && favorite.id == id;
}
}

bool Favorites::contains(const QList<Favorite> &favorites, const QString &type, const QString &id)
{
    return std::ranges::any_of(favorites, [&](const Favorite &favorite) {
        return sameItem(favorite, type, id);
    });
}

QList<Favorite> Favorites::toggled(const QList<Favorite> &favorites, const Favorite &favorite)
{
    QList<Favorite> result;
    for (const Favorite &existing : favorites) {
        if (!sameItem(existing, favorite.type, favorite.id)) {
            result.append(existing);
        }
    }
    if (result.size() == favorites.size()) {
        result.prepend(favorite);
    }
    return result;
}

QByteArray Favorites::toJson(const QList<Favorite> &favorites)
{
    QJsonArray entries;
    for (const Favorite &favorite : favorites) {
        entries.append(QJsonObject{
            {QStringLiteral("type"), favorite.type},
            {QStringLiteral("id"), favorite.id},
            {QStringLiteral("caption"), favorite.caption},
            {QStringLiteral("kind"), favorite.kind},
            {QStringLiteral("preview"), favorite.preview},
            {QStringLiteral("link"), favorite.link},
            {QStringLiteral("video"), favorite.video},
        });
    }
    return QJsonDocument(QJsonObject{{QStringLiteral("favorites"), entries}}).toJson();
}

QList<Favorite> Favorites::fromJson(const QByteArray &json)
{
    QList<Favorite> favorites;
    const QJsonArray entries = QJsonDocument::fromJson(json).object().value(QStringLiteral("favorites")).toArray();
    for (const QJsonValue &entry : entries) {
        const QJsonObject object = entry.toObject();
        const Favorite favorite{
            object.value(QStringLiteral("type")).toString(),
            object.value(QStringLiteral("id")).toString(),
            object.value(QStringLiteral("caption")).toString(),
            object.value(QStringLiteral("kind")).toString(),
            object.value(QStringLiteral("preview")).toString(),
            object.value(QStringLiteral("link")).toString(),
            object.value(QStringLiteral("video")).toString(),
        };
        if (!favorite.type.isEmpty() && !favorite.id.isEmpty()) {
            favorites.append(favorite);
        }
    }
    return favorites;
}
