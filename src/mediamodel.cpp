#include "mediamodel.h"

#include "fuzzyrank.h"
#include "mediaindex.h"
#include "thumbnailcache.h"

#include <QUrl>
#include <QtConcurrentRun>

#include <algorithm>

namespace
{
QString kindName(MediaKind kind)
{
    switch (kind) {
    case MediaKind::Animated:
        return QStringLiteral("animated");
    case MediaKind::Video:
        return QStringLiteral("video");
    case MediaKind::Still:
        break;
    }
    return QStringLiteral("still");
}

bool sameFiles(const QList<MediaItem> &a, const QList<MediaItem> &b)
{
    return std::ranges::equal(a, b, [](const MediaItem &x, const MediaItem &y) {
        return x.path == y.path && x.modified == y.modified;
    });
}
}

MediaModel::MediaModel(ThumbnailCache *thumbnails, QObject *parent)
    : QAbstractListModel(parent)
    , m_thumbnails(thumbnails)
{
}

int MediaModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_visible.size();
}

QVariant MediaModel::data(const QModelIndex &index, int role) const
{
    const auto item = itemAt(index.row());
    if (!item) {
        return {};
    }
    switch (role) {
    case PathRole:
        return item->path;
    case NameRole:
        return item->name;
    case KindRole:
        return kindName(item->kind);
    case ThumbnailRole:
        return QString(QStringLiteral("image://thumb/") + QString::fromLatin1(QUrl::toPercentEncoding(ThumbnailCache::keyFor(*item))));
    default:
        return {};
    }
}

QHash<int, QByteArray> MediaModel::roleNames() const
{
    return {{PathRole, "path"}, {NameRole, "name"}, {KindRole, "kind"}, {ThumbnailRole, "thumbnail"}};
}

QString MediaModel::directory() const
{
    return m_directory;
}

void MediaModel::setDirectory(const QString &directory)
{
    if (directory == m_directory) {
        return;
    }
    m_directory = directory;
    Q_EMIT directoryChanged();
    refresh();
}

QString MediaModel::query() const
{
    return m_query;
}

void MediaModel::setQuery(const QString &query)
{
    if (query == m_query) {
        return;
    }
    m_query = query;
    Q_EMIT queryChanged();
    applyQuery();
}

int MediaModel::total() const
{
    return m_all.size();
}

std::optional<MediaItem> MediaModel::itemAt(int row) const
{
    return row >= 0 && row < m_visible.size() ? std::optional<MediaItem>(m_visible.at(row)) : std::nullopt;
}

void MediaModel::refresh()
{
    const QString directory = m_directory;
    QtConcurrent::run(MediaIndex::scanDirectory, directory).then(this, [this, directory](const QList<MediaItem> &items) {
        adopt(directory, items);
    });
}

void MediaModel::adopt(const QString &scannedDirectory, const QList<MediaItem> &items)
{
    // A scan that finishes after the directory changed again describes the wrong folder.
    if (scannedDirectory != m_directory || sameFiles(items, m_all)) {
        return;
    }
    m_all = items;
    Q_EMIT totalChanged();
    applyQuery();

    // Warm every thumbnail now, so the grid never waits on a thumbnailer while the user is looking.
    QStringList keys;
    for (const MediaItem &item : items) {
        keys.append(ThumbnailCache::keyFor(item));
    }
    m_thumbnails->load(keys);
}

void MediaModel::applyQuery()
{
    beginResetModel();
    m_visible = FuzzyRank::rank(m_all, m_query);
    endResetModel();
}
