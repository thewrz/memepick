#pragma once

#include "favorites.h"

#include <QObject>
#include <optional>

class EmojiModel;
class FavoritesModel;
class GifModel;
class MediaModel;
class PortalPaste;
class QMimeData;

/** What the overlay talks to: open/close state, the active mode and query, and the pick-and-paste action. */
class Picker : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool open READ isOpen NOTIFY openChanged)
    Q_PROPERTY(QString directory READ directory WRITE setDirectory NOTIFY directoryChanged)
    Q_PROPERTY(QString notice READ notice NOTIFY noticeChanged)
    Q_PROPERTY(QStringList modes READ modes CONSTANT)
    Q_PROPERTY(QString mode READ mode WRITE setMode NOTIFY modeChanged)
    Q_PROPERTY(QString query READ query WRITE setQuery NOTIFY queryChanged)
    /** Changes whenever anything is starred or unstarred; bind to it to re-ask isFavorite(). */
    Q_PROPERTY(int favoritesRevision READ favoritesRevision NOTIFY favoritesChanged)

public:
    Picker(MediaModel *media, GifModel *gifs, EmojiModel *emoji, FavoritesModel *favorites, QObject *parent = nullptr);

    bool isOpen() const;
    QString directory() const;
    void setDirectory(const QString &directory);
    /** The last problem worth telling the user about; empty when there is none. */
    QString notice() const;

    /** Mode identifiers in Tab order: "local", "gif", "emoji", "favorites". */
    QStringList modes() const;
    QString mode() const;
    void setMode(const QString &mode);
    /** The typed query; it applies to every mode, so switching mode keeps what was typed. */
    QString query() const;
    void setQuery(const QString &query);

    /** Opens the overlay in @p mode with an empty query; an unknown mode opens the first one. */
    void show(const QString &mode = QString());
    /** Moves @p step modes forward (or back, when negative), wrapping around. */
    Q_INVOKABLE void cycleMode(int step);
    Q_INVOKABLE void dismiss();
    /** Copies the active mode's item at @p row, closes the overlay and pastes into the window behind it. */
    Q_INVOKABLE void choose(int row, bool asFile);
    Q_INVOKABLE void browseForDirectory();
    void setGifKey(const QString &key);

    int favoritesRevision() const;
    Q_INVOKABLE bool isFavorite(const QString &type, const QString &id) const;
    /** Stars or unstars the active mode's item at @p row. */
    Q_INVOKABLE void toggleFavorite(int row);

Q_SIGNALS:
    void openChanged();
    void directoryChanged();
    void noticeChanged();
    void modeChanged();
    void queryChanged();
    void favoritesChanged();

private:
    void setOpen(bool open);
    void setNotice(const QString &notice);

    void copyAndPaste(QMimeData *contents);
    void chooseFavorite(const Favorite &favorite, bool asFile);
    std::optional<Favorite> favoriteAt(int row) const;

    MediaModel *m_model;
    GifModel *m_gifs;
    EmojiModel *m_emoji;
    FavoritesModel *m_favorites;
    int m_favoritesRevision = 0;
    QString m_mode;
    QString m_query;
    PortalPaste *m_paste;
    bool m_open = false;
    QString m_notice;
};
