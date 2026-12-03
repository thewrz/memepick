#pragma once

#include <QLoggingCategory>

/**
 * Log categories. Info and above reach the journal by default:
 *
 *     journalctl --user -t memepick -f
 *
 * Debug detail is switched on with QT_LOGGING_RULES="memepick.*.debug=true".
 */
Q_DECLARE_LOGGING_CATEGORY(lcOverlay)
Q_DECLARE_LOGGING_CATEGORY(lcPaste)
