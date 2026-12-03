#include "mediaindex.h"

#include <QDir>
#include <QDirIterator>
#include <QHash>
#include <QImageReader>
#include <QSet>

#include <KFileMetaData/UserMetaData>

#include <algorithm>

namespace
{
const QHash<QString, MediaKind> &kindsByExtension()
{
    static const QHash<QString, MediaKind> kinds{
        {QStringLiteral("jpg"), MediaKind::Still},     {QStringLiteral("jpeg"), MediaKind::Still}, {QStringLiteral("png"), MediaKind::Still},
        {QStringLiteral("webp"), MediaKind::Still},    {QStringLiteral("avif"), MediaKind::Still}, {QStringLiteral("jxl"), MediaKind::Still},
        {QStringLiteral("heic"), MediaKind::Still},    {QStringLiteral("bmp"), MediaKind::Still},  {QStringLiteral("gif"), MediaKind::Animated},
        {QStringLiteral("apng"), MediaKind::Animated}, {QStringLiteral("mp4"), MediaKind::Video},  {QStringLiteral("mov"), MediaKind::Video},
        {QStringLiteral("webm"), MediaKind::Video},    {QStringLiteral("mkv"), MediaKind::Video},  {QStringLiteral("m4v"), MediaKind::Video},
    };
    return kinds;
}

/** WebP shares one extension between stills and animations, so only the file header can tell. */
MediaKind refineKind(MediaKind kind, const QFileInfo &info)
{
    if (kind != MediaKind::Still || info.suffix().compare(QLatin1String("webp"), Qt::CaseInsensitive) != 0) {
        return kind;
    }
    const QImageReader reader(info.filePath());
    return reader.supportsAnimation() && reader.imageCount() > 1 ? MediaKind::Animated : MediaKind::Still;
}

QString nameRelativeTo(const QDir &root, const QFileInfo &info)
{
    const QString relative = root.relativeFilePath(info.filePath());
    return relative.left(relative.size() - info.suffix().size() - 1);
}
}

std::optional<MediaKind> MediaIndex::kindForFileName(const QString &fileName)
{
    const auto &kinds = kindsByExtension();
    const auto found = kinds.constFind(QFileInfo(fileName).suffix().toLower());
    return found == kinds.constEnd() ? std::nullopt : std::optional<MediaKind>(*found);
}

QString MediaIndex::kindName(MediaKind kind)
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

MediaKind MediaIndex::kindFromName(const QString &name)
{
    for (const MediaKind kind : {MediaKind::Animated, MediaKind::Video}) {
        if (kindName(kind) == name) {
            return kind;
        }
    }
    return MediaKind::Still;
}

QList<MediaItem> MediaIndex::scanDirectory(const QString &root, const QList<MediaItem> &previous)
{
    QHash<QString, const MediaItem *> known;
    for (const MediaItem &item : previous) {
        known.insert(item.path, &item);
    }

    QList<MediaItem> items;
    const QDir rootDir(root);
    // QDir::Hidden is left out on purpose: dot-files and dot-directories are never descended into.
    QDirIterator walker(root, QDir::Files | QDir::NoDotAndDotDot, QDirIterator::Subdirectories | QDirIterator::FollowSymlinks);
    while (walker.hasNext()) {
        const QFileInfo info = walker.nextFileInfo();
        const auto kind = kindForFileName(info.fileName());
        if (!kind) {
            continue;
        }
        const MediaItem *before = known.value(info.filePath());
        const bool unchanged = before && before->modified == info.lastModified();
        // Attributes are re-read every time: editing a tag does not touch the modification time.
        const KFileMetaData::UserMetaData attributes(info.filePath());
        items.append({info.filePath(),
                      nameRelativeTo(rootDir, info),
                      unchanged ? before->kind : refineKind(*kind, info),
                      info.lastModified(),
                      attributes.userComment(),
                      attributes.tags()});
    }
    std::ranges::sort(items, [](const MediaItem &a, const MediaItem &b) {
        return a.modified > b.modified;
    });
    return items;
}

QList<MediaItem> MediaIndex::scanDirectories(const QStringList &roots, const QList<MediaItem> &previous)
{
    QList<MediaItem> items;
    QSet<QString> seen;
    for (const QString &root : roots) {
        for (const MediaItem &item : scanDirectory(root, previous)) {
            // Canonical, so overlapping roots and symlinks do not show the same file twice.
            const QString identity = QFileInfo(item.path).canonicalFilePath();
            if (!seen.contains(identity)) {
                seen.insert(identity);
                items.append(item);
            }
        }
    }
    std::ranges::stable_sort(items, [](const MediaItem &a, const MediaItem &b) {
        return a.modified > b.modified;
    });
    return items;
}

QString MediaIndex::caption(const MediaItem &item)
{
    QStringList parts{item.comment.isEmpty() ? QFileInfo(item.path).completeBaseName() : item.comment};
    for (const QString &tag : item.tags) {
        parts.append(QLatin1Char('#') + tag);
    }
    return parts.join(QLatin1Char(' '));
}

QString MediaIndex::searchText(const MediaItem &item)
{
    return QStringList{item.name, item.tags.join(QLatin1Char(' ')), item.comment}.join(QLatin1Char(' ')).trimmed();
}
