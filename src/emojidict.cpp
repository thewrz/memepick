#include "emojidict.h"

#include <QDataStream>
#include <QFile>
#include <QHash>
#include <QStandardPaths>

namespace
{
/** Guards against reading a corrupt count as a multi-gigabyte allocation. */
constexpr quint32 maxEntries = 100'000;

QString readString(QDataStream &stream)
{
    QByteArray utf8;
    stream >> utf8;
    return QString::fromUtf8(utf8);
}

Emoji readEmoji(QDataStream &stream)
{
    Emoji emoji;
    emoji.glyph = readString(stream);
    emoji.name = readString(stream);
    qint32 category = 0;
    quint32 keywordCount = 0;
    stream >> category >> keywordCount;
    for (quint32 i = 0; i < keywordCount && i < maxEntries && stream.status() == QDataStream::Ok; ++i) {
        emoji.keywords.append(readString(stream));
    }
    return emoji;
}
}

QList<Emoji> EmojiDict::parse(const QByteArray &compressed)
{
    const QByteArray payload = qUncompress(compressed);
    QDataStream stream(payload);
    stream.setByteOrder(QDataStream::LittleEndian);
    quint32 count = 0;
    stream >> count;
    if (stream.status() != QDataStream::Ok || count > maxEntries) {
        return {};
    }

    QList<Emoji> emojis;
    emojis.reserve(count);
    for (quint32 i = 0; i < count; ++i) {
        const Emoji emoji = readEmoji(stream);
        if (stream.status() != QDataStream::Ok || emoji.glyph.isEmpty()) {
            return {};
        }
        emojis.append(emoji);
    }
    return emojis;
}

QList<Emoji> EmojiDict::overlay(const QList<Emoji> &base, const QList<Emoji> &overrides)
{
    QHash<QString, qsizetype> rowOfGlyph;
    for (qsizetype row = 0; row < base.size(); ++row) {
        rowOfGlyph.insert(base.at(row).glyph, row);
    }
    QList<Emoji> merged = base;
    for (const Emoji &emoji : overrides) {
        const auto row = rowOfGlyph.constFind(emoji.glyph);
        if (row == rowOfGlyph.constEnd()) {
            merged.append(emoji);
        } else {
            merged[*row] = emoji;
        }
    }
    return merged;
}

QList<Emoji> EmojiDict::loadInstalled(const QStringList &localeNames)
{
    QList<Emoji> emojis;
    for (const QString &locale : localeNames) {
        const QString path = QStandardPaths::locate(QStandardPaths::GenericDataLocation, QStringLiteral("plasma/emoji/%1.dict").arg(locale));
        QFile file(path);
        if (!path.isEmpty() && file.open(QIODevice::ReadOnly)) {
            emojis = overlay(emojis, parse(file.readAll()));
        }
    }
    return emojis;
}

QString EmojiDict::searchText(const Emoji &emoji)
{
    return emoji.name + QLatin1Char(' ') + emoji.keywords.join(QLatin1Char(' '));
}
