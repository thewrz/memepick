#include "clipboardpayload.h"

#include <QImageReader>
#include <QMimeData>
#include <QUrl>

namespace
{
std::unique_ptr<ObservedMimeData> fileReference(const QString &path)
{
    const QUrl url = QUrl::fromLocalFile(path);
    auto mime = std::make_unique<ObservedMimeData>();
    mime->setUrls({url});
    // GTK and Electron file pastes look for this target rather than text/uri-list.
    mime->setData(QStringLiteral("x-special/gnome-copied-files"), QByteArrayLiteral("copy\n") + url.toEncoded());
    return mime;
}
}

std::unique_ptr<ObservedMimeData> ClipboardPayload::build(const MediaItem &item, Form form)
{
    if (form == Form::File || item.kind != MediaKind::Still) {
        return fileReference(item.path);
    }
    QImageReader reader(item.path);
    reader.setAutoTransform(true);
    const QImage image = reader.read();
    if (image.isNull()) {
        return fileReference(item.path);
    }
    auto mime = std::make_unique<ObservedMimeData>();
    mime->setImageData(image);
    return mime;
}

std::unique_ptr<ObservedMimeData> ClipboardPayload::text(const QString &text)
{
    auto mime = std::make_unique<ObservedMimeData>();
    mime->setText(text);
    return mime;
}
