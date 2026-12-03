#include "picker.h"

#include "clipboardpayload.h"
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
}

Picker::Picker(MediaModel *model, QObject *parent)
    : QObject(parent)
    , m_model(model)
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

void Picker::show()
{
    m_model->refresh();
    setOpen(true);
}

void Picker::dismiss()
{
    setOpen(false);
}

void Picker::choose(int row, bool asFile)
{
    const auto item = m_model->itemAt(row);
    if (!item) {
        return;
    }
    setNotice(QString());
    const auto form = asFile ? ClipboardPayload::Form::File : ClipboardPayload::Form::Auto;
    // Wayland only lets the focused client set the selection, so copy before the overlay closes.
    QGuiApplication::clipboard()->setMimeData(ClipboardPayload::build(*item, form).release());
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
    connect(dialog, &QFileDialog::finished, this, &Picker::show);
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
