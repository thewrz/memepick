#include "picker.h"

#include "clipboardpayload.h"
#include "emojimodel.h"
#include "favoritesmodel.h"
#include "giffetcher.h"
#include "gifmodel.h"
#include "kwinpaste.h"
#include "logging.h"
#include "mediaindex.h"
#include "mediamodel.h"
#include "paster.h"
#include "previewgeometry.h"
#include "releasewait.h"
#include "searchsettle.h"
#include "settings.h"

#include <QClipboard>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QMimeData>
#include <QProcess>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>

#include <utility>

using namespace std::chrono_literals;

namespace
{
/** Time for the compositor to hand keyboard focus back to the window under the overlay. */
constexpr auto focusReturnDelay = 120ms;
/** How long a pick waits for Shift or Ctrl to be let go before pasting anyway. */
constexpr auto releasePatience = 2s;
/** How long typing must pause before the first result's preview comes up. */
constexpr auto previewPause = 500ms;
const QString localMode = QStringLiteral("local");
const QString gifMode = QStringLiteral("gif");
const QString emojiMode = QStringLiteral("emoji");
const QString favoritesMode = QStringLiteral("favorites");
const QString mediaType = QStringLiteral("media");
const QString emojiType = QStringLiteral("emoji");
const QString gifType = QStringLiteral("gif");
/** Set in the environment to leave the paste permission un-asked until something is picked. */
constexpr auto skipPasteSetup = "MEMEPICK_SKIP_PASTE_SETUP";

bool isModifierHeld()
{
    return QGuiApplication::queryKeyboardModifiers() & (Qt::ShiftModifier | Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier);
}

/** Where the one GIF being pasted is kept; a cache folder, so other apps can read it. */
QString gifPasteDirectory()
{
    return QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + QStringLiteral("/gif-paste");
}

Klipy::ContentFilter contentFilter(bool unfiltered)
{
    return unfiltered ? Klipy::ContentFilter::Off : Klipy::ContentFilter::ServiceDefault;
}
}

Picker::Picker(MediaModel *media, GifModel *gifs, EmojiModel *emoji, FavoritesModel *favorites, QObject *parent)
    : QObject(parent)
    , m_model(media)
    , m_gifs(gifs)
    , m_emoji(emoji)
    , m_favorites(favorites)
    , m_mode(localMode)
    , m_paste(new Paster(pasteMethodFromName(Settings::pasteMethod()), Settings::restoreToken(), this))
    , m_fetcher(new GifFetcher(gifPasteDirectory(), {}, this))
    , m_release(new ReleaseWait(isModifierHeld, releasePatience, this))
    , m_settle(new SearchSettle(this))
    , m_gifForm(GifPaste::formFromName(Settings::gifForm()))
    , m_gifUnfiltered(Settings::gifUnfiltered())
{
    m_model->setDirectories(Settings::directories());
    m_gifs->setContentFilter(contentFilter(m_gifUnfiltered));
    connect(m_paste, &Paster::restoreTokenChanged, this, &Settings::setRestoreToken);
    connect(m_settle, &SearchSettle::settledChanged, this, &Picker::searchSettledChanged);
    connect(m_gifs, &GifModel::searchingChanged, this, &Picker::updateSearchBusy);
    connect(m_paste, &Paster::failed, this, [this](const QString &reason) {
        setNotice(tr("Copied, but not pasted: %1").arg(reason));
    });
    connect(m_favorites, &FavoritesModel::changed, this, [this] {
        ++m_favoritesRevision;
        Q_EMIT favoritesChanged();
    });
    connect(m_favorites, &FavoritesModel::saveFailed, this, [this](const QString &reason) {
        setNotice(tr("Favorites could not be saved: %1").arg(reason));
    });
    connect(m_fetcher, &GifFetcher::fetched, this, &Picker::pasteFetchedGif);
    connect(m_fetcher, &GifFetcher::failed, this, [this](const QString &reason) {
        m_pendingGif.reset();
        setNotice(tr("It could not be downloaded: %1.").arg(reason));
    });
    // Asked for up front so the first pick pastes without a wait. A screenshot or test run never
    // picks anything, and a permission dialog would take the keyboard from the overlay it is after.
    if (!qEnvironmentVariableIsSet(skipPasteSetup)) {
        m_paste->prepare();
    }
}

bool Picker::isOpen() const
{
    return m_open;
}

QStringList Picker::directories() const
{
    return m_model->directories();
}

void Picker::setDirectories(const QStringList &directories)
{
    if (directories == m_model->directories()) {
        return;
    }
    Settings::setDirectories(directories);
    m_model->setDirectories(directories);
    Q_EMIT directoriesChanged();
}

void Picker::addDirectory(const QString &directory)
{
    // The folder dialog hands over a file URL; the command line a plain path.
    const QUrl url(directory);
    const QString path = QDir::cleanPath(url.isLocalFile() ? url.toLocalFile() : directory);
    if (!path.isEmpty() && !directories().contains(path)) {
        setDirectories(directories() + QStringList{path});
    }
}

void Picker::removeDirectory(const QString &directory)
{
    QStringList remaining = directories();
    remaining.removeAll(directory);
    setDirectories(remaining);
}

bool Picker::isGifKeySet() const
{
    return m_gifs->isConfigured();
}

QString Picker::gifForm() const
{
    return GifPaste::formName(m_gifForm);
}

void Picker::setGifForm(const QString &form)
{
    const GifPaste::Form chosen = GifPaste::formFromName(form);
    if (chosen == m_gifForm) {
        return;
    }
    m_gifForm = chosen;
    Settings::setGifForm(GifPaste::formName(chosen));
    Q_EMIT gifFormChanged();
}

bool Picker::isGifUnfiltered() const
{
    return m_gifUnfiltered;
}

void Picker::setGifUnfiltered(bool unfiltered)
{
    if (unfiltered == m_gifUnfiltered) {
        return;
    }
    m_gifUnfiltered = unfiltered;
    Settings::setGifUnfiltered(unfiltered);
    m_gifs->setContentFilter(contentFilter(unfiltered));
    Q_EMIT gifUnfilteredChanged();
}

QStringList Picker::gifFormOrder() const
{
    QStringList names;
    for (const GifPaste::Form form : GifPaste::formOrder(m_gifForm)) {
        names.append(GifPaste::formName(form));
    }
    return names;
}

QString Picker::pasteMethod() const
{
    return pasteMethodName(m_paste->method());
}

void Picker::setPasteMethod(const QString &method)
{
    const PasteMethod chosen = pasteMethodFromName(method);
    if (chosen == m_paste->method()) {
        return;
    }
    Settings::setPasteMethod(pasteMethodName(chosen));
    m_paste->setMethod(chosen);
    Q_EMIT pasteMethodChanged();
}

bool Picker::isKWinPasteAvailable() const
{
    return KWinPaste::isAvailable();
}

QString Picker::configFile() const
{
    return Settings::configFilePath();
}

void Picker::openSettings()
{
    qCInfo(lcOverlay) << "settings window requested";
    setOpen(false);
    Q_EMIT settingsRequested();
}

void Picker::openShortcutSettings()
{
    if (!QProcess::startDetached(QStringLiteral("kcmshell6"), {QStringLiteral("kcm_keys")})) {
        setNotice(tr("Could not open the shortcut settings; look for Memepick under Shortcuts in System Settings"));
    }
}

QString Picker::notice() const
{
    return m_notice;
}

QStringList Picker::modes() const
{
    return {localMode, gifMode, emojiMode, favoritesMode};
}

QString Picker::mode() const
{
    return m_mode;
}

void Picker::setMode(const QString &mode)
{
    if (mode == m_mode || !modes().contains(mode)) {
        return;
    }
    m_mode = mode;
    m_gifs->setActive(m_open && m_mode == gifMode);
    updateSearchBusy();
    Q_EMIT modeChanged();
}

void Picker::cycleMode(int step)
{
    const QStringList all = modes();
    const qsizetype next = (all.indexOf(m_mode) + step) % all.size();
    setMode(all.at(next < 0 ? next + all.size() : next));
}

QString Picker::query() const
{
    return m_query;
}

void Picker::setQuery(const QString &query)
{
    if (query == m_query) {
        return;
    }
    m_query = query;
    m_model->setQuery(query);
    m_gifs->setQuery(query);
    m_emoji->setQuery(query);
    m_favorites->setQuery(query);
    // Nobody is typing while the overlay is closed; the query is only being cleared for next time.
    m_settle->restart(m_open ? previewPause : 0ms);
    Q_EMIT queryChanged();
}

bool Picker::isSearchSettled() const
{
    return m_settle->isSettled();
}

QRectF Picker::previewRect(const QRectF &tile, const QSizeF &source, const QRectF &bounds) const
{
    return PreviewGeometry::place(tile, source, bounds);
}

void Picker::updateSearchBusy()
{
    // Only the GIF search fetches anything; the other modes answer as each key is typed.
    m_settle->setBusy(m_mode == gifMode && m_gifs->isSearching());
}

void Picker::show(const QString &mode)
{
    qCInfo(lcOverlay) << "show requested, mode" << (mode.isEmpty() ? QStringLiteral("(default)") : mode) << "- currently" << (m_open ? "open" : "closed");
    // Every opening starts the same way, so the keystrokes to reach something never vary.
    setMode(modes().contains(mode) ? mode : localMode);
    setQuery(QString());
    m_model->refresh();
    setOpen(true);
}

void Picker::dismiss()
{
    qCInfo(lcOverlay) << "dismissed without a pick";
    m_release->cancel();
    setOpen(false);
}

void Picker::overlayClosedExternally()
{
    if (m_open) {
        qCWarning(lcOverlay) << "the overlay window was closed from outside; marking the picker closed";
        m_release->cancel();
        setOpen(false);
    }
}

void Picker::choose(int row, int modifiers)
{
    if (const auto favorite = favoriteAt(row)) {
        chooseFavorite(*favorite, Qt::KeyboardModifiers::fromInt(modifiers));
    }
}

std::optional<Favorite> Picker::favoriteAt(int row) const
{
    if (m_mode == favoritesMode) {
        return m_favorites->itemAt(row);
    }
    if (m_mode == gifMode) {
        const auto gif = m_gifs->itemAt(row);
        return gif ? std::optional<Favorite>({gifType, gif->slug, Klipy::caption(*gif), {}, gif->still.toString(), gif->link.toString(), gif->video.toString()}) : std::nullopt;
    }
    if (m_mode == emojiMode) {
        const auto emoji = m_emoji->itemAt(row);
        return emoji ? std::optional<Favorite>({emojiType, emoji->glyph, emoji->name}) : std::nullopt;
    }
    const auto item = m_model->itemAt(row);
    return item ? std::optional<Favorite>({mediaType, item->path, MediaIndex::caption(*item), MediaIndex::kindName(item->kind)}) : std::nullopt;
}

void Picker::chooseFavorite(const Favorite &favorite, Qt::KeyboardModifiers modifiers)
{
    qCInfo(lcOverlay).noquote() << "picked a" << favorite.type << "item in mode" << m_mode << "with modifiers" << modifiers.toInt();
    if (favorite.type == gifType) {
        chooseGif(favorite, GifPaste::formFor(m_gifForm, modifiers));
        return;
    }
    abandonGifDownload();
    if (favorite.type == mediaType) {
        if (!QFileInfo::exists(favorite.id)) {
            setNotice(tr("%1 is no longer there").arg(favorite.id));
            return;
        }
        const MediaItem item{favorite.id, {}, MediaIndex::kindFromName(favorite.kind), {}};
        const bool asFile = modifiers.testFlag(Qt::ShiftModifier);
        copyAndPaste(ClipboardPayload::build(item, asFile ? ClipboardPayload::Form::File : ClipboardPayload::Form::Auto).release());
        return;
    }
    copyAndPaste(ClipboardPayload::text(favorite.id).release());
}

void Picker::chooseGif(const Favorite &gif, GifPaste::Form form)
{
    abandonGifDownload();
    if (form == GifPaste::Form::Link) {
        m_gifs->registerShare(gif.id, m_query);
        copyAndPaste(ClipboardPayload::text(gif.link).release());
        return;
    }
    const bool asVideo = form == GifPaste::Form::Video;
    const QUrl source(asVideo ? gif.video : gif.link);
    if (!GifPaste::isFetchable(source)) {
        setNotice(asVideo ? tr("There is no video of this GIF to paste. One starred a while ago has to be starred again.") : tr("This GIF cannot be downloaded."));
        return;
    }
    // The file itself is fetched and pasted the way a local one is. The overlay stays open
    // meanwhile: only the focused window may copy.
    m_pendingGif = PendingGif{gif.id, m_query, asVideo ? MediaKind::Video : MediaKind::Animated};
    setNotice(asVideo ? tr("Downloading the video…") : tr("Downloading the GIF…"));
    m_fetcher->fetch(source, gif.id, form);
}

void Picker::pasteFetchedGif(const QString &path)
{
    if (!m_pendingGif) {
        return;
    }
    const PendingGif gif = *std::exchange(m_pendingGif, std::nullopt);
    m_gifs->registerShare(gif.slug, gif.query);
    const MediaItem item{path, {}, gif.kind, {}};
    copyAndPaste(ClipboardPayload::build(item, ClipboardPayload::Form::Auto).release());
}

void Picker::abandonGifDownload()
{
    if (!m_pendingGif) {
        return;
    }
    qCInfo(lcOverlay) << "gave up on the GIF being downloaded";
    m_pendingGif.reset();
    m_fetcher->cancel();
    setNotice(QString());
}

void Picker::setGifKey(const QString &key)
{
    Settings::setGifKey(key.trimmed());
    m_gifs->setKey(key.trimmed());
    Q_EMIT gifKeyChanged();
}

int Picker::favoritesRevision() const
{
    return m_favoritesRevision;
}

bool Picker::isFavorite(const QString &type, const QString &id) const
{
    return m_favorites->contains(type, id);
}

void Picker::toggleFavorite(int row)
{
    if (const auto favorite = favoriteAt(row)) {
        m_favorites->toggle(*favorite);
    }
}

void Picker::copyAndPaste(ObservedMimeData *contents)
{
    setNotice(QString());
    // Everything that reads the clipboard shows up here: the clipboard manager straight after
    // the copy, then the app pasted into. A sandboxed app's file request goes through the file
    // transfer portal inside Qt and is not seen.
    qCInfo(lcOverlay).noquote() << "clipboard offers" << contents->formats().join(QLatin1String(", "));
    connect(contents, &ObservedMimeData::requested, this, [](const QString &format) {
        qCInfo(lcOverlay).noquote() << "clipboard format requested:" << format;
    });
    // Wayland only lets the focused client set the selection, so copy before the overlay closes.
    QGuiApplication::clipboard()->setMimeData(contents);
    // The overlay closes when the pick's modifier keys are let go: the keystroke sent next must
    // arrive as Ctrl+V, not Ctrl+Shift+V, and only this window hears about the release.
    m_release->then([this] {
        setOpen(false);
        QTimer::singleShot(focusReturnDelay, m_paste, &Paster::paste);
    });
}

void Picker::setOpen(bool open)
{
    if (open == m_open) {
        return;
    }
    m_open = open;
    qCInfo(lcOverlay) << (open ? "opening" : "closing");
    if (!open) {
        abandonGifDownload();
    }
    m_gifs->setActive(m_open && m_mode == gifMode);
    Q_EMIT openChanged();
}

void Picker::setNotice(const QString &notice)
{
    if (notice == m_notice) {
        return;
    }
    m_notice = notice;
    Q_EMIT noticeChanged();
}
