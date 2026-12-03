#pragma once

#include <QLoggingCategory>

/**
 * Log categories. Info and above reach the journal by default, with the category in the
 * QT_CATEGORY field:
 *
 *     journalctl --user QT_CATEGORY=memepick.overlay + QT_CATEGORY=memepick.paste -f
 *
 * memepick.index reports each rescan that found the media folders changed.
 *
 * Debug detail is switched on with QT_LOGGING_RULES="memepick.*.debug=true".
 */
Q_DECLARE_LOGGING_CATEGORY(lcOverlay)
Q_DECLARE_LOGGING_CATEGORY(lcPaste)
Q_DECLARE_LOGGING_CATEGORY(lcIndex)
