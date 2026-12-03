#pragma once

#include <QByteArray>
#include <QString>
#include <QUrl>

#include <chrono>
#include <optional>

/** The rules for turning a picked online GIF into a local file that can be pasted as an image. */
namespace GifPaste
{
/** The bounds on one download. */
struct Limits {
    /** The largest GIF downloaded for a paste; chat apps refuse uploads well below this. */
    qint64 maxBytes = 20 * 1024 * 1024;
    /** How long a download may take before the pick is given up on. */
    std::chrono::milliseconds time = std::chrono::seconds(15);
};

/** Whether @p url is something to download: an https address with a host, nothing else. */
bool isFetchable(const QUrl &url);
/** Whether @p bytes start like a GIF, so an error page is never pasted as one. */
bool isGif(const QByteArray &bytes);
/** A file name for the provider's @p slug that cannot leave the folder it is written to. */
QString fileName(const QString &slug);

/**
 * Writes @p bytes into @p directory (created when missing) as the only file there, so no more
 * than the last picked GIF is ever kept. Returns the file's path, or nothing if it could not be
 * written.
 */
std::optional<QString> store(const QString &directory, const QString &slug, const QByteArray &bytes);
/** Removes every GIF kept in @p directory. */
void clear(const QString &directory);
}
