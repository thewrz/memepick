#include "clipboardpayload.h"
#include "fuzzyrank.h"
#include "mediaindex.h"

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
        QCOMPARE(names(FuzzyRank::rank(items, QStringLiteral("  "))), names(items));
    }

    void queryFiltersNonMatches()
    {
        const QList<MediaItem> items{item(QStringLiteral("epic_cat")), item(QStringLiteral("caveman_rock_true"))};
        QCOMPARE(names(FuzzyRank::rank(items, QStringLiteral("ecat"))), QStringList{QStringLiteral("epic_cat")});
        QVERIFY(FuzzyRank::rank(items, QStringLiteral("zzz")).isEmpty());
    }

    void tighterMatchRanksFirst()
    {
        const QList<MediaItem> items{item(QStringLiteral("concatenate_all")), item(QStringLiteral("cat"))};
        QCOMPARE(FuzzyRank::rank(items, QStringLiteral("cat")).constFirst().name, QStringLiteral("cat"));
    }

    void everyWordMustMatchInAnyOrder()
    {
        const QList<MediaItem> items{item(QStringLiteral("evil_cat_sink")), item(QStringLiteral("epic_cat"))};
        QCOMPARE(names(FuzzyRank::rank(items, QStringLiteral("sink cat"))), QStringList{QStringLiteral("evil_cat_sink")});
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
