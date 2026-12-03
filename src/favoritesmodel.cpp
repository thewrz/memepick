#include "favoritesmodel.h"

#include "fuzzyrank.h"
#include "mediaitem.h"
#include "thumbnailcache.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUrl>

namespace
{
QString storePath()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/favorites.json");
}

QList<Favorite> loadStored()
{
    QFile file(storePath());
    return file.open(QIODevice::ReadOnly) ? Favorites::fromJson(file.readAll()) : QList<Favorite>();
}

/** Empty on success, otherwise why the favorites could not be written. */
QString store(const QList<Favorite> &favorites)
{
    const QString path = storePath();
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(Favorites::toJson(favorites)) < 0 || !file.commit()) {
        return file.errorString();
    }
    return {};
}

QString thumbnailUrl(const Favorite &favorite)
{
    if (favorite.type == QLatin1String("gif")) {
        return favorite.preview;
    }
    if (favorite.type != QLatin1String("media")) {
        return {};
    }
    const MediaItem item{favorite.id, {}, MediaKind::Still, QFileInfo(favorite.id).lastModified()};
    return QStringLiteral("image://thumb/") + QString::fromLatin1(QUrl::toPercentEncoding(ThumbnailCache::keyFor(item)));
}
}

FavoritesModel::FavoritesModel(QObject *parent)
    : QAbstractListModel(parent)
    , m_all(loadStored())
    , m_visible(m_all)
{
}

int FavoritesModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_visible.size();
}

QVariant FavoritesModel::data(const QModelIndex &index, int role) const
{
    const auto favorite = itemAt(index.row());
    if (!favorite) {
        return {};
    }
    const bool isMedia = favorite->type == QLatin1String("media");
    switch (role) {
    case TypeRole:
        return favorite->type;
    case NameRole:
    case CaptionRole:
        return favorite->caption;
    case KindRole:
        return isMedia ? favorite->kind : QStringLiteral("animated");
    case PathRole:
        return isMedia ? favorite->id : QString();
    case ThumbnailRole:
        return thumbnailUrl(*favorite);
    case GlyphRole:
        return favorite->type == QLatin1String("emoji") ? favorite->id : QString();
    case PlayRole:
        // A starred GIF keeps no small animation, so its tile plays the full one.
        return favorite->link;
    default:
        return {};
    }
}

QHash<int, QByteArray> FavoritesModel::roleNames() const
{
    return {{TypeRole, "type"},   {NameRole, "name"},           {CaptionRole, "caption"}, {KindRole, "kind"},
            {PathRole, "path"},   {ThumbnailRole, "thumbnail"}, {GlyphRole, "glyph"},     {PlayRole, "play"}};
}

void FavoritesModel::setQuery(const QString &query)
{
    m_query = query;
    applyQuery();
}

std::optional<Favorite> FavoritesModel::itemAt(int row) const
{
    return row >= 0 && row < m_visible.size() ? std::optional<Favorite>(m_visible.at(row)) : std::nullopt;
}

bool FavoritesModel::contains(const QString &type, const QString &id) const
{
    return Favorites::contains(m_all, type, id);
}

void FavoritesModel::toggle(const Favorite &favorite)
{
    m_all = Favorites::toggled(m_all, favorite);
    applyQuery();
    Q_EMIT changed();
    if (const QString problem = store(m_all); !problem.isEmpty()) {
        Q_EMIT saveFailed(problem);
    }
}

void FavoritesModel::applyQuery()
{
    beginResetModel();
    m_visible = FuzzyRank::rank(m_all, m_query, [](const Favorite &favorite) {
        return favorite.caption;
    });
    endResetModel();
}
