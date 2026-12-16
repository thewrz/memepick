#pragma once

#include "favorites.h"
#include "gifpaste.h"
#include "mediaitem.h"

#include <QObject>
#include <QRectF>
#include <QSizeF>
#include <optional>

class EmojiModel;
class FavoritesModel;
class GifFetcher;
class GifModel;
class MediaModel;
class ObservedMimeData;
class Paster;
class ReleaseWait;
class SearchSettle;

/** What the overlay talks to: open/close state, the active mode and query, and the pick-and-paste action. */
class Picker : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool open READ isOpen NOTIFY openChanged)
    Q_PROPERTY(QStringList directories READ directories WRITE setDirectories NOTIFY directoriesChanged)
    Q_PROPERTY(bool gifKeySet READ isGifKeySet NOTIFY gifKeyChanged)
    /** The form an online GIF is pasted in on a plain Enter: "gif", "video" or "link". */
    Q_PROPERTY(QString gifForm READ gifForm WRITE setGifForm NOTIFY gifFormChanged)
    /** The forms as Enter, Shift+Enter and Ctrl+Enter paste them, for the key hints. */
    Q_PROPERTY(QStringList gifFormOrder READ gifFormOrder NOTIFY gifFormChanged)
    /** Whether GIF search shows NSFW results, with KLIPY's content filter off. */
    Q_PROPERTY(bool gifUnfiltered READ isGifUnfiltered WRITE setGifUnfiltered NOTIFY gifUnfilteredChanged)
    /** How a pick is pasted: "kwin", "portal" or "manual" (copied only). */
    Q_PROPERTY(QString pasteMethod READ pasteMethod WRITE setPasteMethod NOTIFY pasteMethodChanged)
    /** Whether KWin can type the paste here; asked again each time the settings are opened. */
    Q_PROPERTY(bool kwinPasteAvailable READ isKWinPasteAvailable NOTIFY settingsRequested)
    Q_PROPERTY(QString configFile READ configFile CONSTANT)
    Q_PROPERTY(QString notice READ notice NOTIFY noticeChanged)
    Q_PROPERTY(QStringList modes READ modes CONSTANT)
    Q_PROPERTY(QString mode READ mode WRITE setMode NOTIFY modeChanged)
    Q_PROPERTY(QString query READ query WRITE setQuery NOTIFY queryChanged)
    /** True once typing has paused and the results for the query are in; the first result's preview waits for it. */
    Q_PROPERTY(bool searchSettled READ isSearchSettled NOTIFY searchSettledChanged)
    /** Changes whenever anything is starred or unstarred; bind to it to re-ask isFavorite(). */
    Q_PROPERTY(int favoritesRevision READ favoritesRevision NOTIFY favoritesChanged)

public:
    Picker(MediaModel *media, GifModel *gifs, EmojiModel *emoji, FavoritesModel *favorites, QObject *parent = nullptr);

    bool isOpen() const;
    QStringList directories() const;
    void setDirectories(const QStringList &directories);
    /** Adds a folder (a local path or file URL) to pick from; one already listed is left alone. */
    Q_INVOKABLE void addDirectory(const QString &directory);
    Q_INVOKABLE void removeDirectory(const QString &directory);
    bool isGifKeySet() const;
    QString gifForm() const;
    void setGifForm(const QString &form);
    QStringList gifFormOrder() const;
    bool isGifUnfiltered() const;
    void setGifUnfiltered(bool unfiltered);
    QString pasteMethod() const;
    void setPasteMethod(const QString &method);
    bool isKWinPasteAvailable() const;
    QString configFile() const;
    /** The last problem worth telling the user about; empty when there is none. */
    QString notice() const;

    /** Mode identifiers in Tab order: "local", "gif", "emoji", "favorites". */
    QStringList modes() const;
    QString mode() const;
    void setMode(const QString &mode);
    /** The typed query; it applies to every mode, so switching mode keeps what was typed. */
    QString query() const;
    void setQuery(const QString &query);
    bool isSearchSettled() const;
    /** Where the uncropped preview of the tile at @p tile goes; see PreviewGeometry::place(). */
    Q_INVOKABLE QRectF previewRect(const QRectF &tile, const QSizeF &source, const QRectF &bounds) const;

    /** Opens the overlay in @p mode with an empty query; an unknown mode opens the first one. */
    void show(const QString &mode = QString());
    /** Moves @p step modes forward (or back, when negative), wrapping around. */
    Q_INVOKABLE void cycleMode(int step);
    Q_INVOKABLE void dismiss();
    /**
     * Called by the overlay when its window went away without the picker asking (the compositor
     * closed the surface), so the two do not disagree about whether the picker is open.
     */
    Q_INVOKABLE void overlayClosedExternally();
    /**
     * Copies the active mode's item at @p row, closes the overlay and, unless the paste method is
     * "manual", pastes into the window behind it. @p modifiers are the keys held (Qt::KeyboardModifiers): Shift pastes a local
     * file as a file reference instead of image data; for an online GIF, Shift and Ctrl paste
     * the second and third of gifFormOrder().
     */
    Q_INVOKABLE void choose(int row, int modifiers);
    Q_INVOKABLE void setGifKey(const QString &key);
    /** Closes the overlay and asks for the settings window. */
    Q_INVOKABLE void openSettings();
    /** Opens the desktop's own shortcut settings, where the global shortcut is changed. */
    Q_INVOKABLE void openShortcutSettings();

    int favoritesRevision() const;
    Q_INVOKABLE bool isFavorite(const QString &type, const QString &id) const;
    /** Stars or unstars the active mode's item at @p row. */
    Q_INVOKABLE void toggleFavorite(int row);

Q_SIGNALS:
    void openChanged();
    void directoriesChanged();
    void gifKeyChanged();
    void gifFormChanged();
    void gifUnfilteredChanged();
    void pasteMethodChanged();
    void settingsRequested();
    void noticeChanged();
    void modeChanged();
    void queryChanged();
    void searchSettledChanged();
    void favoritesChanged();

private:
    void setOpen(bool open);
    void setNotice(const QString &notice);
    void updateSearchBusy();

    void copyAndPaste(ObservedMimeData *contents);
    void chooseFavorite(const Favorite &favorite, Qt::KeyboardModifiers modifiers);
    void chooseGif(const Favorite &gif, GifPaste::Form form);
    void pasteFetchedGif(const QString &path);
    void abandonGifDownload();
    std::optional<Favorite> favoriteAt(int row) const;

    MediaModel *m_model;
    GifModel *m_gifs;
    EmojiModel *m_emoji;
    FavoritesModel *m_favorites;
    int m_favoritesRevision = 0;
    QString m_mode;
    QString m_query;
    Paster *m_paste;
    GifFetcher *m_fetcher;
    /** Holds the close-and-paste back while a pick's Shift or Ctrl is still down. */
    ReleaseWait *m_release;
    SearchSettle *m_settle;
    GifPaste::Form m_gifForm;
    bool m_gifUnfiltered;
    /** The GIF being downloaded for a paste, the query it was found with, and what it will be pasted as. */
    struct PendingGif {
        QString slug;
        QString query;
        MediaKind kind;
    };
    std::optional<PendingGif> m_pendingGif;
    bool m_open = false;
    QString m_notice;
};
