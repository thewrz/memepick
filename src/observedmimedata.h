#pragma once

#include <QMimeData>

/**
 * Clipboard contents that report each format a receiver asks for. On Wayland nothing is handed
 * over when copying: the formats are only advertised, and whoever pastes requests the one it
 * wants. Which one it requested is the only thing a receiver reveals about how it will treat a
 * paste, so it is worth seeing.
 */
class ObservedMimeData : public QMimeData
{
    Q_OBJECT

Q_SIGNALS:
    /** @p format was just read, by a receiver or by anything else that looked at the clipboard. */
    void requested(const QString &format) const;

protected:
    QVariant retrieveData(const QString &format, QMetaType type) const override;
};
