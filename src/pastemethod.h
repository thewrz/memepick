#pragma once

#include <QString>

/** How a pick gets from the clipboard into the app behind the picker. */
enum class PasteMethod {
    /** KWin types Ctrl+V for us; the portal does where KWin is not there to ask. */
    KWin,
    /** The desktop portal types Ctrl+V, after asking the user once. */
    Portal,
    /** Nothing is typed; the user pastes. */
    Manual,
};

/** The name a method is saved and shown to QML under: "kwin", "portal" or "manual". */
QString pasteMethodName(PasteMethod method);
/** The method called @p name; anything unknown is KWin. */
PasteMethod pasteMethodFromName(const QString &name);
