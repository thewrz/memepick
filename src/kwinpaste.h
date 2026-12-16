#pragma once

/**
 * Sends Ctrl+V to the focused window through KWin's own typing protocol, the one its desktop
 * portal uses as well. Unlike the portal it asks for no permission and shows no tray icon.
 *
 * Each call opens a connection to the compositor and closes it again, so there is no session to
 * keep alive, and KWin lets go of any key still down when the connection ends.
 */
namespace KWinPaste
{
enum class Result {
    Sent,
    /** Not running under KWin, or KWin does not offer typing to this app (a sandboxed one, say). */
    Unavailable,
    /** KWin dropped the connection; whether the keys arrived is unknown. */
    Failed,
};

/** Whether sendCtrlV() has a KWin to send through. */
bool isAvailable();
Result sendCtrlV();
}
