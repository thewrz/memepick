#include "picker.h"

#include "clipboardpayload.h"
#include "emojimodel.h"
#include "mediamodel.h"
#include "portalpaste.h"
#include "settings.h"

#include <QClipboard>
#include <QFileDialog>
#include <QGuiApplication>
#include <QMimeData>
#include <QTimer>

using namespace std::chrono_literals;

namespace
{
/** Time for the compositor to hand keyboard focus back to the window under the overlay. */
constexpr auto focusReturnDelay = 120ms;
const QString localMode = QStringLiteral("local");
const QString emojiMode = QStringLiteral("emoji");
}

Picker::Picker(MediaModel *media, EmojiModel *emoji, QObject *parent)
    : QObject(parent)
    , m_model(media)
    , m_emoji(emoji)
    , m_mode(localMode)
    , m_paste(new PortalPaste(Settings::restoreToken(), this))
{
    m_model->setDirectory(Settings::directory());
    connect(m_paste, &PortalPaste::restoreTokenChanged, this, &Settings::setRestoreToken);
    connect(m_paste, &PortalPaste::failed, this, [this](const QString &reason) {
        setNotice(tr("Copied, but not pasted: %1").arg(reason));
    });
    m_paste->prepare();
}

bool Picker::isOpen() const
{
    return m_open;
}

QString Picker::directory() const
{
    return m_model->directory();
}

void Picker::setDirectory(const QString &directory)
{
    if (directory == m_model->directory()) {
        return;
    }
    Settings::setDirectory(directory);
    m_model->setDirectory(directory);
    Q_EMIT directoryChanged();
}

QString Picker::notice() const
{
    return m_notice;
}

QStringList Picker::modes() const
{
    return {localMode, emojiMode};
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
    m_emoji->setQuery(query);
    Q_EMIT queryChanged();
}

void Picker::show(const QString &mode)
{
    // Every opening starts the same way, so the keystrokes to reach something never vary.
    setMode(modes().contains(mode) ? mode : localMode);
    setQuery(QString());
    m_model->refresh();
    setOpen(true);
}

void Picker::dismiss()
{
    setOpen(false);
}

void Picker::choose(int row, bool asFile)
{
    if (m_mode == emojiMode) {
        if (const auto emoji = m_emoji->itemAt(row)) {
            auto *text = new QMimeData;
            text->setText(emoji->glyph);
            copyAndPaste(text);
        }
        return;
    }
    if (const auto item = m_model->itemAt(row)) {
        const auto form = asFile ? ClipboardPayload::Form::File : ClipboardPayload::Form::Auto;
        copyAndPaste(ClipboardPayload::build(*item, form).release());
    }
}

void Picker::copyAndPaste(QMimeData *contents)
{
    setNotice(QString());
    // Wayland only lets the focused client set the selection, so copy before the overlay closes.
    QGuiApplication::clipboard()->setMimeData(contents);
    setOpen(false);
    QTimer::singleShot(focusReturnDelay, m_paste, &PortalPaste::paste);
}

void Picker::browseForDirectory()
{
    // The overlay sits above normal windows, so it has to step aside for the dialog.
    setOpen(false);
    auto *dialog = new QFileDialog(nullptr, tr("Choose the folder to pick from"), directory());
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setFileMode(QFileDialog::Directory);
    dialog->setOption(QFileDialog::ShowDirsOnly);
    connect(dialog, &QFileDialog::fileSelected, this, &Picker::setDirectory);
    connect(dialog, &QFileDialog::finished, this, [this] {
        show();
    });
    dialog->open();
}

void Picker::setOpen(bool open)
{
    if (open == m_open) {
        return;
    }
    m_open = open;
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
