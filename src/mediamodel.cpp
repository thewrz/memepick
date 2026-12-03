#include "mediamodel.h"

#include "fuzzyrank.h"
#include "logging.h"
#include "mediaindex.h"
#include "thumbnailcache.h"

#include <QUrl>
#include <QtConcurrentRun>

#include <algorithm>

using namespace std::chrono_literals;

namespace
{
/** Roughly what the thumbnail cache holds: the first dozens of screens of an unfiltered grid. */
constexpr qsizetype warmCount = 400;
/** How long the folders must be quiet before a change is acted on; a bulk rename or a sync is one change. */
constexpr auto watchSettle = 750ms;

bool sameFiles(const QList<MediaItem> &a, const QList<MediaItem> &b)
{
    return std::ranges::equal(a, b, [](const MediaItem &x, const MediaItem &y) {
        return x.path == y.path && x.modified == y.modified && x.comment == y.comment && x.tags == y.tags;
    });
}
}

MediaModel::MediaModel(ThumbnailCache *thumbnails, QObject *parent)
    : QAbstractListModel(parent)
    , m_thumbnails(thumbnails)
    , m_watch(watchSettle)
{
    connect(&m_watch, &DirectoryWatch::changed, this, [this] {
        qCInfo(lcIndex) << "the media folders changed on disk; rescanning";
        refresh();
    });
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
    case CaptionRole:
        return MediaIndex::caption(*item);
    case KindRole:
        return MediaIndex::kindName(item->kind);
    case ThumbnailRole:
        return QString(QStringLiteral("image://thumb/") + QString::fromLatin1(QUrl::toPercentEncoding(ThumbnailCache::keyFor(*item))));
    default:
        return {};
    }
}

QHash<int, QByteArray> MediaModel::roleNames() const
{
    return {{PathRole, "path"}, {NameRole, "name"}, {CaptionRole, "caption"}, {KindRole, "kind"}, {ThumbnailRole, "thumbnail"}};
}

QStringList MediaModel::directories() const
{
    return m_directories;
}

void MediaModel::setDirectories(const QStringList &directories)
{
    if (directories == m_directories) {
        return;
    }
    m_directories = directories;
    m_watch.setDirectories(directories);
    refresh();
}

void MediaModel::setQuery(const QString &query)
{
    if (query == m_query) {
        return;
    }
    m_query = query;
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
    if (m_scanning) {
        m_rescanWanted = true;
        return;
    }
    m_scanning = true;
    const QStringList directories = m_directories;
    QtConcurrent::run(MediaIndex::scanDirectories, directories, m_all).then(this, [this, directories](const QList<MediaItem> &items) {
        m_scanning = false;
        adopt(directories, items);
        if (std::exchange(m_rescanWanted, false)) {
            refresh();
        }
    });
}

void MediaModel::adopt(const QStringList &scannedDirectories, const QList<MediaItem> &items)
{
    // A scan that finishes after the directories changed again describes the wrong folders.
    if (scannedDirectories != m_directories || sameFiles(items, m_all)) {
        return;
    }
    qCInfo(lcIndex) << "index updated:" << m_all.size() << "->" << items.size() << "files";
    m_all = items;
    Q_EMIT totalChanged();
    applyQuery();

    // Warm the newest thumbnails now, so the grid never waits on a thumbnailer while the user is
    // looking. Bounded: a huge folder would only push its own first screens out of the cache.
    QStringList keys;
    for (const MediaItem &item : items.first(qMin(items.size(), warmCount))) {
        keys.append(ThumbnailCache::keyFor(item));
    }
    m_thumbnails->warm(keys);
}

void MediaModel::applyQuery()
{
    beginResetModel();
    m_visible = FuzzyRank::rank(m_all, m_query, MediaIndex::searchText);
    endResetModel();
}
