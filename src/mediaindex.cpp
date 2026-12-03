#include "mediaindex.h"

#include <QDir>
#include <QDirIterator>
#include <QHash>
#include <QImageReader>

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

QList<MediaItem> MediaIndex::scanDirectory(const QString &root)
{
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
        items.append({info.filePath(), nameRelativeTo(rootDir, info), refineKind(*kind, info), info.lastModified()});
    }
    std::ranges::sort(items, [](const MediaItem &a, const MediaItem &b) {
        return a.modified > b.modified;
    });
    return items;
}
