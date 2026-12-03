#pragma once

#include <QByteArray>
#include <QList>
#include <QString>
#include <QUrl>

#include <chrono>
#include <optional>

/**
 * The rules for pasting a picked online GIF.
 *
 * What arrives depends on the receiving app's media handling, not on anything the clipboard can
 * tell apart: an app that keeps an attachment as the file it was given shows a GIF file
 * animated, while one that turns every image into a "photo" keeps a single frame and only has
 * motion in videos. So the same animation can be handed over in more than one container.
 */
namespace GifPaste
{
enum class Form {
    /** The GIF file: stays a GIF wherever attachments are kept as files. */
    Gif,
    /** The same animation as a silent MP4: moves everywhere video does. */
    Video,
    /** Only the address, as text. */
    Link,
};

/** The name a form is saved and shown to QML under: "gif", "video" or "link". */
QString formName(Form form);
/** The form called @p name; anything unknown is a GIF. */
Form formFromName(const QString &name);
/** Every form, @p preferred first and the others in their declared order. */
QList<Form> formOrder(Form preferred);
/**
 * The form a pick asks for: the first of formOrder() on its own, the second with Shift held, the
 * third with Ctrl. Other modifiers are ignored.
 */
Form formFor(Form preferred, Qt::KeyboardModifiers modifiers);

/** The bounds on one download. */
struct Limits {
    /** The largest file downloaded for a paste; chat apps refuse uploads well below this. */
    qint64 maxBytes = 20 * 1024 * 1024;
    /** How long a download may take before the pick is given up on. */
    std::chrono::milliseconds time = std::chrono::seconds(15);
};

/** Whether @p url is something to download: an https address with a host, nothing else. */
bool isFetchable(const QUrl &url);
/** Whether @p bytes start like the container @p form names, so an error page is never pasted as media. */
bool matches(Form form, const QByteArray &bytes);
/** A file name for the provider's @p slug that cannot leave the folder it is written to. */
QString fileName(const QString &slug, Form form);

/**
 * Writes @p bytes into @p directory (created when missing) as the only file there, so no more
 * than the last picked GIF is ever kept. Returns the file's path, or nothing if it could not be
 * written.
 */
std::optional<QString> store(const QString &directory, const QString &slug, Form form, const QByteArray &bytes);
/** Removes everything kept in @p directory. */
void clear(const QString &directory);
}
