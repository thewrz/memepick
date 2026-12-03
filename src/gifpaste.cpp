#include "gifpaste.h"

#include <QDir>
#include <QRegularExpression>
#include <QSaveFile>

namespace
{
constexpr qsizetype longestBaseName = 80;
const QString extension = QStringLiteral(".gif");
}

bool GifPaste::isFetchable(const QUrl &url)
{
    return url.isValid() && url.scheme() == QLatin1String("https") && !url.host().isEmpty();
}

bool GifPaste::isGif(const QByteArray &bytes)
{
    return bytes.startsWith("GIF87a") || bytes.startsWith("GIF89a");
}

QString GifPaste::fileName(const QString &slug)
{
    static const QRegularExpression unsafe(QStringLiteral("[^A-Za-z0-9_]+"));
    static const QRegularExpression edges(QStringLiteral("^-+|-+$"));
    QString base = slug;
    base.replace(unsafe, QStringLiteral("-")).remove(edges).truncate(longestBaseName);
    return (base.isEmpty() ? QStringLiteral("gif") : base) + extension;
}

std::optional<QString> GifPaste::store(const QString &directory, const QString &slug, const QByteArray &bytes)
{
    if (!QDir().mkpath(directory)) {
        return std::nullopt;
    }
    clear(directory);
    const QString path = QDir(directory).filePath(fileName(slug));
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
        return std::nullopt;
    }
    return path;
}

void GifPaste::clear(const QString &directory)
{
    const QDir folder(directory);
    for (const QString &name : folder.entryList({QLatin1Char('*') + extension}, QDir::Files)) {
        QFile::remove(folder.filePath(name));
    }
}
