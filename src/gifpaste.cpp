#include "gifpaste.h"

#include <QDir>
#include <QRegularExpression>
#include <QSaveFile>

namespace
{
constexpr qsizetype longestBaseName = 80;
const QList<GifPaste::Form> allForms{GifPaste::Form::Gif, GifPaste::Form::Video, GifPaste::Form::Link};

QString extension(GifPaste::Form form)
{
    return form == GifPaste::Form::Video ? QStringLiteral(".mp4") : QStringLiteral(".gif");
}
}

QString GifPaste::formName(Form form)
{
    switch (form) {
    case Form::Video:
        return QStringLiteral("video");
    case Form::Link:
        return QStringLiteral("link");
    case Form::Gif:
        break;
    }
    return QStringLiteral("gif");
}

GifPaste::Form GifPaste::formFromName(const QString &name)
{
    for (const Form form : allForms) {
        if (formName(form) == name) {
            return form;
        }
    }
    return Form::Gif;
}

QList<GifPaste::Form> GifPaste::formOrder(Form preferred)
{
    QList<Form> order{preferred};
    for (const Form form : allForms) {
        if (form != preferred) {
            order.append(form);
        }
    }
    return order;
}

GifPaste::Form GifPaste::formFor(Form preferred, Qt::KeyboardModifiers modifiers)
{
    const QList<Form> order = formOrder(preferred);
    if (modifiers.testFlag(Qt::ShiftModifier)) {
        return order.at(1);
    }
    return modifiers.testFlag(Qt::ControlModifier) ? order.at(2) : order.at(0);
}

bool GifPaste::isFetchable(const QUrl &url)
{
    return url.isValid() && url.scheme() == QLatin1String("https") && !url.host().isEmpty();
}

bool GifPaste::matches(Form form, const QByteArray &bytes)
{
    switch (form) {
    case Form::Gif:
        return bytes.startsWith("GIF87a") || bytes.startsWith("GIF89a");
    case Form::Video:
        // An MP4 opens with a box whose type, after its four-byte length, is "ftyp".
        return bytes.mid(4, 4) == "ftyp";
    case Form::Link:
        break;
    }
    return false;
}

QString GifPaste::fileName(const QString &slug, Form form)
{
    static const QRegularExpression unsafe(QStringLiteral("[^A-Za-z0-9_]+"));
    static const QRegularExpression edges(QStringLiteral("^-+|-+$"));
    QString base = slug;
    base.replace(unsafe, QStringLiteral("-")).remove(edges).truncate(longestBaseName);
    return (base.isEmpty() ? QStringLiteral("gif") : base) + extension(form);
}

std::optional<QString> GifPaste::store(const QString &directory, const QString &slug, Form form, const QByteArray &bytes)
{
    if (!QDir().mkpath(directory)) {
        return std::nullopt;
    }
    clear(directory);
    const QString path = QDir(directory).filePath(fileName(slug, form));
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
        return std::nullopt;
    }
    return path;
}

void GifPaste::clear(const QString &directory)
{
    const QDir folder(directory);
    for (const QString &name : folder.entryList(QDir::Files)) {
        QFile::remove(folder.filePath(name));
    }
}
