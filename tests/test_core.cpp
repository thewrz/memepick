#include "clipboardpayload.h"
#include "emojidict.h"
#include "fuzzyrank.h"
#include "mediaindex.h"

#include <QDataStream>
#include <QFile>
#include <QImage>
#include <QMimeData>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

namespace
{
MediaItem item(const QString &name, MediaKind kind = MediaKind::Still)
{
    return MediaItem{QStringLiteral("/memes/") + name + QStringLiteral(".png"), name, kind, {}};
}

QStringList names(const QList<MediaItem> &items)
{
    QStringList result;
    for (const MediaItem &entry : items) {
        result << entry.name;
    }
    return result;
}

QList<MediaItem> rankByName(const QList<MediaItem> &items, const QString &query)
{
    return FuzzyRank::rank(items, query, [](const MediaItem &entry) {
        return entry.name;
    });
}

/** Serialises entries the way Plasma's emoji dictionaries are laid out on disk. */
QByteArray dictOf(const QList<Emoji> &emojis)
{
    QByteArray payload;
    QDataStream stream(&payload, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream << quint32(emojis.size());
    for (const Emoji &emoji : emojis) {
        stream << emoji.glyph.toUtf8() << emoji.name.toUtf8() << qint32(1) << quint32(emoji.keywords.size());
        for (const QString &keyword : emoji.keywords) {
            stream << keyword.toUtf8();
        }
    }
    return qCompress(payload);
}

void touch(const QString &path)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("x");
}
}

class CoreTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void kindFollowsExtension()
    {
        QCOMPARE(MediaIndex::kindForFileName(QStringLiteral("a.JPG")), MediaKind::Still);
        QCOMPARE(MediaIndex::kindForFileName(QStringLiteral("a.gif")), MediaKind::Animated);
        QCOMPARE(MediaIndex::kindForFileName(QStringLiteral("a.mov")), MediaKind::Video);
        QVERIFY(!MediaIndex::kindForFileName(QStringLiteral("notes.txt")).has_value());
        QVERIFY(!MediaIndex::kindForFileName(QStringLiteral("noextension")).has_value());
    }

    void scanIsRecursiveAndSkipsHiddenAndUnsupported()
    {
        QTemporaryDir dir;
        QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("cats/.thumbs")));
        touch(dir.filePath(QStringLiteral("epic_cat.gif")));
        touch(dir.filePath(QStringLiteral("cats/sink.jpg")));
        touch(dir.filePath(QStringLiteral("cats/.thumbs/hidden.png")));
        touch(dir.filePath(QStringLiteral(".secret.png")));
        touch(dir.filePath(QStringLiteral("readme.txt")));

        QStringList found = names(MediaIndex::scanDirectory(dir.path()));
        found.sort();
        QCOMPARE(found, QStringList({QStringLiteral("cats/sink"), QStringLiteral("epic_cat")}));
    }

    void scanOfMissingDirectoryIsEmpty()
    {
        QVERIFY(MediaIndex::scanDirectory(QStringLiteral("/nonexistent/memepick")).isEmpty());
    }

    void emptyQueryKeepsOrder()
    {
        const QList<MediaItem> items{item(QStringLiteral("b")), item(QStringLiteral("a"))};
        QCOMPARE(names(rankByName(items, QStringLiteral("  "))), names(items));
    }

    void queryFiltersNonMatches()
    {
        const QList<MediaItem> items{item(QStringLiteral("epic_cat")), item(QStringLiteral("caveman_rock_true"))};
        QCOMPARE(names(rankByName(items, QStringLiteral("ecat"))), QStringList{QStringLiteral("epic_cat")});
        QVERIFY(rankByName(items, QStringLiteral("zzz")).isEmpty());
    }

    void tighterMatchRanksFirst()
    {
        const QList<MediaItem> items{item(QStringLiteral("concatenate_all")), item(QStringLiteral("cat"))};
        QCOMPARE(rankByName(items, QStringLiteral("cat")).constFirst().name, QStringLiteral("cat"));
    }

    void everyWordMustMatchInAnyOrder()
    {
        const QList<MediaItem> items{item(QStringLiteral("evil_cat_sink")), item(QStringLiteral("epic_cat"))};
        QCOMPARE(names(rankByName(items, QStringLiteral("sink cat"))), QStringList{QStringLiteral("evil_cat_sink")});
    }

    void emojiDictRoundTrips()
    {
        const QList<Emoji> written{{QStringLiteral("😀"), QStringLiteral("grinning face"), {QStringLiteral("happy"), QStringLiteral("smile")}},
                                   {QStringLiteral("🚀"), QStringLiteral("rocket"), {}}};
        const QList<Emoji> read = EmojiDict::parse(dictOf(written));
        QCOMPARE(read.size(), 2);
        QCOMPARE(read.at(0).glyph, QStringLiteral("😀"));
        QCOMPARE(read.at(0).name, QStringLiteral("grinning face"));
        QCOMPARE(read.at(0).keywords, QStringList({QStringLiteral("happy"), QStringLiteral("smile")}));
        QCOMPARE(read.at(1).glyph, QStringLiteral("🚀"));
    }

    void malformedEmojiDictIsEmpty()
    {
        QVERIFY(EmojiDict::parse(QByteArrayLiteral("not a dictionary")).isEmpty());
        QVERIFY(EmojiDict::parse({}).isEmpty());
        const QByteArray valid = dictOf({{QStringLiteral("🚀"), QStringLiteral("rocket"), {}}});
        QByteArray truncatedPayload = qUncompress(valid);
        truncatedPayload.chop(3);
        QVERIFY(EmojiDict::parse(qCompress(truncatedPayload)).isEmpty());
    }

    void regionalEmojiOverridesKeepBaseOrder()
    {
        const QList<Emoji> base{{QStringLiteral("😀"), QStringLiteral("grinning face"), {}}, {QStringLiteral("🚀"), QStringLiteral("rocket"), {}}};
        const QList<Emoji> regional{{QStringLiteral("🚀"), QStringLiteral("rocket ship"), {}}, {QStringLiteral("🍁"), QStringLiteral("maple leaf"), {}}};
        const QList<Emoji> merged = EmojiDict::overlay(base, regional);
        QCOMPARE(merged.size(), 3);
        QCOMPARE(merged.at(0).name, QStringLiteral("grinning face"));
        QCOMPARE(merged.at(1).name, QStringLiteral("rocket ship"));
        QCOMPARE(merged.at(2).glyph, QStringLiteral("🍁"));
    }

    void emojiIsFoundByKeyword()
    {
        const QList<Emoji> emojis{{QStringLiteral("🚀"), QStringLiteral("rocket"), {QStringLiteral("space")}},
                                  {QStringLiteral("😀"), QStringLiteral("grinning face"), {QStringLiteral("happy")}}};
        const QList<Emoji> ranked = FuzzyRank::rank(emojis, QStringLiteral("happy"), EmojiDict::searchText);
        QCOMPARE(ranked.size(), 1);
        QCOMPARE(ranked.constFirst().glyph, QStringLiteral("😀"));
    }

    void stillBecomesImageData()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("red.png"));
        QImage image(4, 4, QImage::Format_RGB32);
        image.fill(Qt::red);
        QVERIFY(image.save(path));

        const auto mime = ClipboardPayload::build({path, QStringLiteral("red"), MediaKind::Still, {}}, ClipboardPayload::Form::Auto);
        QVERIFY(mime->hasImage());
        QVERIFY(!mime->hasUrls());
    }

    void stillWithLyingExtensionIsStillImageData()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("actually_png.jpg"));
        QImage image(4, 4, QImage::Format_RGB32);
        image.fill(Qt::blue);
        QVERIFY(image.save(path, "PNG"));

        const auto mime = ClipboardPayload::build({path, QStringLiteral("actually_png"), MediaKind::Still, {}}, ClipboardPayload::Form::Auto);
        QVERIFY(mime->hasImage());
    }

    void animatedVideoAndForcedFileBecomeFileReference()
    {
        const QUrl expected = QUrl::fromLocalFile(QStringLiteral("/memes/a.png"));
        const auto animated = ClipboardPayload::build(item(QStringLiteral("a"), MediaKind::Animated), ClipboardPayload::Form::Auto);
        QCOMPARE(animated->urls(), QList<QUrl>{expected});
        QVERIFY(!animated->hasImage());

        const auto video = ClipboardPayload::build(item(QStringLiteral("a"), MediaKind::Video), ClipboardPayload::Form::Auto);
        QCOMPARE(video->urls(), QList<QUrl>{expected});

        const auto forced = ClipboardPayload::build(item(QStringLiteral("a")), ClipboardPayload::Form::File);
        QCOMPARE(forced->urls(), QList<QUrl>{expected});
        QVERIFY(!forced->hasImage());
    }

    void undecodableStillFallsBackToFileReference()
    {
        const auto mime = ClipboardPayload::build(item(QStringLiteral("missing")), ClipboardPayload::Form::Auto);
        QVERIFY(mime->hasUrls());
        QVERIFY(!mime->hasImage());
    }
};

QTEST_GUILESS_MAIN(CoreTest)
#include "test_core.moc"
