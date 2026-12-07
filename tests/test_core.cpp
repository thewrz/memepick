#include "clipboardpayload.h"
#include "directorywatch.h"
#include "emojidict.h"
#include "favorites.h"
#include "fuzzyrank.h"
#include "giffetcher.h"
#include "gifpaste.h"
#include "klipy.h"
#include "mediaindex.h"
#include "releasewait.h"
#include "requestbudget.h"

#include <KFileMetaData/UserMetaData>

#include <QDataStream>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QMimeData>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

using namespace std::chrono_literals;

namespace
{
MediaItem item(const QString &name, MediaKind kind = MediaKind::Still)
{
    return MediaItem{QStringLiteral("/memes/") + name + QStringLiteral(".png"), name, kind, {}, {}, {}};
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

/** Short, so the suite stays fast; the service waits longer. */
constexpr auto watchSettle = 50ms;
constexpr auto watchPatience = 3s;

void touch(const QString &path)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("x");
}

const QByteArray tinyGif = QByteArrayLiteral("GIF89a") + QByteArray(64, '\x01');
const QByteArray tinyVideo = QByteArray(4, '\0') + QByteArrayLiteral("ftypisom") + QByteArray(64, '\x01');

/** Answers every request on a local port with one fixed body, the way a media CDN would. */
class OneBodyServer : public QTcpServer
{
public:
    explicit OneBodyServer(const QByteArray &body, const QByteArray &status = QByteArrayLiteral("200 OK"))
    {
        connect(this, &QTcpServer::newConnection, this, [this, body, status] {
            QTcpSocket *socket = nextPendingConnection();
            connect(socket, &QTcpSocket::readyRead, socket, [socket, body, status] {
                socket->readAll();
                socket->write("HTTP/1.1 " + status + "\r\nContent-Length: " + QByteArray::number(body.size()) + "\r\nConnection: close\r\n\r\n" + body);
                socket->disconnectFromHost();
            });
            connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
        });
        listen(QHostAddress::LocalHost);
    }

    QUrl url() const
    {
        return QUrl(QStringLiteral("http://127.0.0.1:%1/cat.gif").arg(serverPort()));
    }
};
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

    void severalFoldersScanAsOneListWithoutDuplicates()
    {
        QTemporaryDir first;
        QTemporaryDir second;
        touch(first.filePath(QStringLiteral("a.png")));
        touch(second.filePath(QStringLiteral("b.gif")));
        QVERIFY(QFile::link(first.filePath(QStringLiteral("a.png")), second.filePath(QStringLiteral("same_as_a.png"))));

        QStringList found = names(MediaIndex::scanDirectories({first.path(), second.path(), first.path()}));
        found.sort();
        QCOMPARE(found, QStringList({QStringLiteral("a"), QStringLiteral("b")}));
        QVERIFY(MediaIndex::scanDirectories({}).isEmpty());
    }

    void scanOfMissingDirectoryIsEmpty()
    {
        QVERIFY(MediaIndex::scanDirectory(QStringLiteral("/nonexistent/memepick")).isEmpty());
    }

    void captionPrefersCommentAndAppendsHashtags()
    {
        MediaItem plain = item(QStringLiteral("cats/evil_cat_sink"));
        QCOMPARE(MediaIndex::caption(plain), QStringLiteral("evil_cat_sink"));

        MediaItem described = plain;
        described.comment = QStringLiteral("cat plotting in the sink");
        described.tags = {QStringLiteral("cat"), QStringLiteral("evil")};
        QCOMPARE(MediaIndex::caption(described), QStringLiteral("cat plotting in the sink #cat #evil"));
    }

    void tagsAndCommentAreSearchable()
    {
        MediaItem tagged = item(QStringLiteral("IMG_0042"));
        tagged.tags = {QStringLiteral("reaction")};
        tagged.comment = QStringLiteral("surprised pikachu");
        const QList<MediaItem> items{item(QStringLiteral("other")), tagged};
        const auto rank = [&items](const QString &query) {
            return names(FuzzyRank::rank(items, query, MediaIndex::searchText));
        };
        QCOMPARE(rank(QStringLiteral("reaction")), QStringList{QStringLiteral("IMG_0042")});
        QCOMPARE(rank(QStringLiteral("pikachu")), QStringList{QStringLiteral("IMG_0042")});
    }

    void scanReadsTagsAndCommentFromExtendedAttributes()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("a.png"));
        touch(path);
        KFileMetaData::UserMetaData attributes(path);
        if (attributes.setTags({QStringLiteral("reaction")}) != KFileMetaData::UserMetaData::NoError) {
            QSKIP("The temporary directory's filesystem does not support user extended attributes");
        }
        attributes.setUserComment(QStringLiteral("hello"));

        const QList<MediaItem> items = MediaIndex::scanDirectory(dir.path());
        QCOMPARE(items.size(), 1);
        QCOMPARE(items.constFirst().tags, QStringList{QStringLiteral("reaction")});
        QCOMPARE(items.constFirst().comment, QStringLiteral("hello"));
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

    void benchmarkRankingTwentyThousandItems()
    {
        QList<MediaItem> items;
        for (int i = 0; i < 20000; ++i) {
            items.append(item(QStringLiteral("folder%1/reaction_meme_number_%2").arg(i % 40).arg(i)));
        }
        QBENCHMARK {
            QVERIFY(!FuzzyRank::rank(items, QStringLiteral("react 19"), MediaIndex::searchText).isEmpty());
        }
    }

    void benchmarkRescanningFiveThousandFiles()
    {
        QTemporaryDir dir;
        for (int i = 0; i < 5000; ++i) {
            touch(dir.filePath(QStringLiteral("meme_%1.webp").arg(i)));
        }
        const QList<MediaItem> first = MediaIndex::scanDirectory(dir.path());
        QCOMPARE(first.size(), 5000);
        QBENCHMARK {
            QCOMPARE(MediaIndex::scanDirectory(dir.path(), first).size(), 5000);
        }
    }

    void renamingAFileIsNoticed()
    {
        QTemporaryDir dir;
        touch(dir.filePath(QStringLiteral("before.png")));
        DirectoryWatch watch(watchSettle);
        watch.setDirectories({dir.path()});
        QSignalSpy changed(&watch, &DirectoryWatch::changed);

        QVERIFY(QFile::rename(dir.filePath(QStringLiteral("before.png")), dir.filePath(QStringLiteral("after.png"))));
        QVERIFY(changed.wait(watchPatience));
    }

    void rewritingAFileInPlaceIsNoticed()
    {
        QTemporaryDir dir;
        touch(dir.filePath(QStringLiteral("meme.png")));
        DirectoryWatch watch(watchSettle);
        watch.setDirectories({dir.path()});
        QSignalSpy changed(&watch, &DirectoryWatch::changed);

        touch(dir.filePath(QStringLiteral("meme.png")));
        QVERIFY(changed.wait(watchPatience));
    }

    void aFileAddedToAFolderMadeLaterIsNoticed()
    {
        QTemporaryDir dir;
        DirectoryWatch watch(watchSettle);
        watch.setDirectories({dir.path()});
        QSignalSpy changed(&watch, &DirectoryWatch::changed);

        QVERIFY(QDir(dir.path()).mkdir(QStringLiteral("reactions")));
        QVERIFY(changed.wait(watchPatience));
        touch(dir.filePath(QStringLiteral("reactions/new.png")));
        QVERIFY(changed.wait(watchPatience));
    }

    void aBurstOfChangesIsReportedOnce()
    {
        QTemporaryDir dir;
        DirectoryWatch watch(watchSettle);
        watch.setDirectories({dir.path()});
        QSignalSpy changed(&watch, &DirectoryWatch::changed);

        for (int i = 0; i < 50; ++i) {
            touch(dir.filePath(QStringLiteral("meme_%1.png").arg(i)));
        }
        QVERIFY(changed.wait(watchPatience));
        QTest::qWait(3 * watchSettle);
        QCOMPARE(changed.size(), 1);
    }

    void aFolderNoLongerListedIsNotWatched()
    {
        QTemporaryDir kept;
        QTemporaryDir dropped;
        DirectoryWatch watch(watchSettle);
        watch.setDirectories({kept.path(), dropped.path()});
        watch.setDirectories({kept.path()});
        QSignalSpy changed(&watch, &DirectoryWatch::changed);

        touch(dropped.filePath(QStringLiteral("ignored.png")));
        QVERIFY(!changed.wait(3 * watchSettle));
        touch(kept.filePath(QStringLiteral("seen.png")));
        QVERIFY(changed.wait(watchPatience));
    }

    void togglingAFavoriteAddsItFirstThenRemovesIt()
    {
        const Favorite rocket{QStringLiteral("emoji"), QStringLiteral("🚀"), QStringLiteral("rocket")};
        const Favorite cat{QStringLiteral("media"), QStringLiteral("/memes/cat.gif"), QStringLiteral("cat"), QStringLiteral("animated")};

        const QList<Favorite> one = Favorites::toggled({}, rocket);
        const QList<Favorite> two = Favorites::toggled(one, cat);
        QCOMPARE(two, QList<Favorite>({cat, rocket}));
        QVERIFY(Favorites::contains(two, QStringLiteral("emoji"), QStringLiteral("🚀")));
        // Same id under another type is a different item.
        QVERIFY(!Favorites::contains(two, QStringLiteral("media"), QStringLiteral("🚀")));

        QCOMPARE(Favorites::toggled(two, rocket), QList<Favorite>{cat});
        QCOMPARE(one, QList<Favorite>{rocket});
    }

    void favoritesRoundTripThroughJson()
    {
        const QList<Favorite> favorites{
            {QStringLiteral("gif"), QStringLiteral("42"), QStringLiteral("Hello"), {}, QStringLiteral("https://x/p.jpg"), QStringLiteral("https://x/a.gif"),
             QStringLiteral("https://x/a.mp4")},
            {QStringLiteral("media"), QStringLiteral("/memes/cat.gif"), QStringLiteral("cat"), QStringLiteral("animated")},
        };
        QCOMPARE(Favorites::fromJson(Favorites::toJson(favorites)), favorites);
    }

    void unreadableFavoritesAreEmptyAndIncompleteEntriesDropped()
    {
        QVERIFY(Favorites::fromJson(QByteArrayLiteral("not json")).isEmpty());
        QVERIFY(Favorites::fromJson(QByteArrayLiteral("[1,2]")).isEmpty());
        const QByteArray json = QByteArrayLiteral(R"({"favorites":[{"type":"emoji"},{"type":"emoji","id":"x","caption":"ok"}]})");
        QCOMPARE(Favorites::fromJson(json).size(), 1);
    }

    void klipyRequestsSearchOrTrending()
    {
        const QUrl search = Klipy::requestUrl(QStringLiteral("KEY"), QStringLiteral(" happy cat "), 2);
        QCOMPARE(search.path(), QStringLiteral("/api/v1/KEY/gifs/search"));
        QCOMPARE(search.query(QUrl::FullyEncoded), QStringLiteral("q=happy%20cat&page=2&per_page=50"));

        const QUrl trending = Klipy::requestUrl(QStringLiteral("KEY"), QStringLiteral("  "), 1);
        QCOMPARE(trending.path(), QStringLiteral("/api/v1/KEY/gifs/trending"));
        QCOMPARE(trending.query(), QStringLiteral("page=1&per_page=50"));

        QCOMPARE(Klipy::shareUrl(QStringLiteral("KEY"), QStringLiteral("hello-hi-662")).path(), QStringLiteral("/api/v1/KEY/gifs/share/hello-hi-662"));
    }

    void klipyUnfilteredRequestsTurnTheContentFilterOff()
    {
        // Left out, KLIPY applies its own default filter level; "off" is the only way to lift it.
        const QUrl search = Klipy::requestUrl(QStringLiteral("KEY"), QStringLiteral("cat"), 1, Klipy::ContentFilter::Off);
        QCOMPARE(search.query(), QStringLiteral("q=cat&page=1&per_page=50&content_filter=off"));

        const QUrl trending = Klipy::requestUrl(QStringLiteral("KEY"), QString(), 1, Klipy::ContentFilter::Off);
        QCOMPARE(trending.query(), QStringLiteral("page=1&per_page=50&content_filter=off"));

        const QUrl filtered = Klipy::requestUrl(QStringLiteral("KEY"), QStringLiteral("cat"), 1, Klipy::ContentFilter::ServiceDefault);
        QCOMPARE(filtered.query(), QStringLiteral("q=cat&page=1&per_page=50"));
    }

    void klipyResponseBecomesResults()
    {
        // The envelope and field names documented at docs.klipy.com/gifs-api/gifs-trending-api.
        // moc misreads "//" inside a raw string as a comment, so the host is spliced in afterwards.
        QByteArray json = QByteArrayLiteral(R"({"result":true,"data":{"data":[
            {"id":8041071659142944,"slug":"hello-hi-662","title":"Hello","tags":["hi","wave"],"type":"gif","file":{
                "hd":{"gif":{"url":"BASE/hd.gif","width":498,"height":498,"size":4001918},
                      "mp4":{"url":"BASE/hd.mp4"},
                      "webp":{"url":"BASE/hd.webp"}},
                "sm":{"jpg":{"url":"BASE/sm.jpg"},"webp":{"url":"BASE/sm.webp"},
                      "gif":{"url":"BASE/sm.gif"}}}},
            {"slug":"only-medium","title":"","file":{"md":{"gif":{"url":"BASE/md.gif"},
                      "jpg":{"url":"BASE/md.jpg"},"webp":{"url":"BASE/md.webp"}}}},
            {"slug":"no-media","title":"Broken","file":{}}
        ],"current_page":1,"per_page":24,"has_next":true}})");
        json.replace("BASE", "https://static.klipy.com");

        const Klipy::Page page = Klipy::parse(json);
        QVERIFY(page.error.isEmpty());
        QVERIFY(page.hasNext);
        QCOMPARE(page.results.size(), 2);

        const GifResult hello = page.results.at(0);
        QCOMPARE(hello.slug, QStringLiteral("hello-hi-662"));
        QCOMPARE(hello.still, QUrl(QStringLiteral("https://static.klipy.com/sm.jpg")));
        QCOMPARE(hello.animated, QUrl(QStringLiteral("https://static.klipy.com/sm.webp")));
        QCOMPARE(hello.link, QUrl(QStringLiteral("https://static.klipy.com/hd.gif")));
        QCOMPARE(hello.video, QUrl(QStringLiteral("https://static.klipy.com/hd.mp4")));
        QCOMPARE(Klipy::caption(hello), QStringLiteral("Hello #hi #wave"));

        const GifResult fallback = page.results.at(1);
        QCOMPARE(fallback.link, QUrl(QStringLiteral("https://static.klipy.com/md.gif")));
        QCOMPARE(fallback.still, QUrl(QStringLiteral("https://static.klipy.com/md.jpg")));
        QVERIFY(fallback.video.isEmpty());
        QCOMPARE(Klipy::caption(fallback), QStringLiteral("only-medium"));
    }

    void klipyErrorsAreReported()
    {
        const QByteArray refused = QByteArrayLiteral(R"({"result":false,"errors":{"message":["The provided API key is invalid."]}})");
        QCOMPARE(Klipy::parse(refused).error, QStringLiteral("The provided API key is invalid."));
        QVERIFY(!Klipy::parse(QByteArrayLiteral("<html>gateway timeout</html>")).error.isEmpty());
    }

    void budgetRefillsAsRequestsLeaveTheWindow()
    {
        using namespace std::chrono_literals;
        const QDateTime start = QDateTime::fromSecsSinceEpoch(1'000'000);
        RequestBudget budget(2, 60s);
        QCOMPARE(budget.remaining(start), 2);
        QCOMPARE(budget.untilAvailable(start), 0s);

        QVERIFY(budget.spend(start));
        QVERIFY(budget.spend(start.addSecs(10)));
        QCOMPARE(budget.remaining(start.addSecs(20)), 0);
        QVERIFY(!budget.spend(start.addSecs(20)));
        // The first request leaves the window 60 s after it was made.
        QCOMPARE(budget.untilAvailable(start.addSecs(20)), 40s);

        QCOMPARE(budget.remaining(start.addSecs(61)), 1);
        QVERIFY(budget.spend(start.addSecs(61)));
        QCOMPARE(budget.untilAvailable(start.addSecs(61)), 9s);
        QCOMPARE(budget.remaining(start.addSecs(200)), 2);
    }

    void klipyTreatsAOneLetterQueryAsTrending()
    {
        QCOMPARE(Klipy::effectiveQuery(QStringLiteral(" c ")), QString());
        QCOMPARE(Klipy::effectiveQuery(QStringLiteral(" Cat ")), QStringLiteral("cat"));
    }

    void shortQueriesWaitLongerBeforeSearching()
    {
        using namespace std::chrono_literals;
        QCOMPARE(Klipy::typingPause(QStringLiteral("ca")), 1200ms);
        QCOMPARE(Klipy::typingPause(QStringLiteral("cat")), 1200ms);
        QCOMPARE(Klipy::typingPause(QStringLiteral("cats")), 500ms);
        // Clearing the box goes back to trending, which is normally already remembered.
        QCOMPARE(Klipy::typingPause(QString()), 500ms);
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

        const auto mime = ClipboardPayload::build({path, QStringLiteral("red"), MediaKind::Still, {}, {}, {}}, ClipboardPayload::Form::Auto);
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

        const auto mime = ClipboardPayload::build({path, QStringLiteral("actually_png"), MediaKind::Still, {}, {}, {}}, ClipboardPayload::Form::Auto);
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

    void anActionRunsAtOnceWhenNoModifierIsHeld()
    {
        ReleaseWait wait([] { return false; }, 1s);
        int runs = 0;
        wait.then([&runs] { ++runs; });
        QCOMPARE(runs, 1);
    }

    void anActionWaitsForTheModifierToBeReleased()
    {
        bool held = true;
        ReleaseWait wait([&held] { return held; }, 5s);
        int runs = 0;
        wait.then([&runs] { ++runs; });
        QTest::qWait(60);
        QCOMPARE(runs, 0);

        held = false;
        QTRY_COMPARE_WITH_TIMEOUT(runs, 1, 1000);
        QTest::qWait(40);
        QCOMPARE(runs, 1);
    }

    void aModifierThatIsNeverReleasedStopsDelayingAfterThePatience()
    {
        ReleaseWait wait([] { return true; }, 100ms);
        int runs = 0;
        wait.then([&runs] { ++runs; });
        QCOMPARE(runs, 0);
        QTRY_COMPARE_WITH_TIMEOUT(runs, 1, 1000);
    }

    void aCancelledWaitNeverRunsItsAction()
    {
        bool held = true;
        ReleaseWait wait([&held] { return held; }, 5s);
        int runs = 0;
        wait.then([&runs] { ++runs; });
        wait.cancel();
        held = false;
        QTest::qWait(60);
        QCOMPARE(runs, 0);
    }

    void readingAFormatFromThePayloadIsReported()
    {
        const auto file = ClipboardPayload::build(item(QStringLiteral("a"), MediaKind::Animated), ClipboardPayload::Form::Auto);
        QSignalSpy fileRequests(file.get(), &ObservedMimeData::requested);
        QVERIFY(!file->data(QStringLiteral("text/uri-list")).isEmpty());
        QCOMPARE(fileRequests.size(), 1);
        QCOMPARE(fileRequests.first().first().toString(), QStringLiteral("text/uri-list"));

        const auto link = ClipboardPayload::text(QStringLiteral("https://example.invalid/a.gif"));
        QSignalSpy linkRequests(link.get(), &ObservedMimeData::requested);
        QCOMPARE(link->data(QStringLiteral("text/plain")), QByteArrayLiteral("https://example.invalid/a.gif"));
        QCOMPARE(linkRequests.first().first().toString(), QStringLiteral("text/plain"));
    }

    void undecodableStillFallsBackToFileReference()
    {
        const auto mime = ClipboardPayload::build(item(QStringLiteral("missing")), ClipboardPayload::Form::Auto);
        QVERIFY(mime->hasUrls());
        QVERIFY(!mime->hasImage());
    }

    void onlyHttpsGifAddressesAreFetched()
    {
        QVERIFY(GifPaste::isFetchable(QUrl(QStringLiteral("https://static.klipy.com/ii/a/b.gif"))));
        QVERIFY(!GifPaste::isFetchable(QUrl(QStringLiteral("http://static.klipy.com/ii/a/b.gif"))));
        QVERIFY(!GifPaste::isFetchable(QUrl(QStringLiteral("file:///etc/passwd"))));
        QVERIFY(!GifPaste::isFetchable(QUrl(QStringLiteral("https:///nohost.gif"))));
        QVERIFY(!GifPaste::isFetchable(QUrl()));
    }

    void aSlugBecomesASafeFileNameForItsContainer()
    {
        using GifPaste::Form;
        QCOMPARE(GifPaste::fileName(QStringLiteral("hello-hi-662"), Form::Gif), QStringLiteral("hello-hi-662.gif"));
        QCOMPARE(GifPaste::fileName(QStringLiteral("hello-hi-662"), Form::Video), QStringLiteral("hello-hi-662.mp4"));
        QCOMPARE(GifPaste::fileName(QStringLiteral("../../etc/passwd"), Form::Gif), QStringLiteral("etc-passwd.gif"));
        QCOMPARE(GifPaste::fileName(QStringLiteral("///"), Form::Gif), QStringLiteral("gif.gif"));
        QCOMPARE(GifPaste::fileName(QString(300, QLatin1Char('a')), Form::Gif).size(), 84);
    }

    void downloadedBytesMustBeTheContainerAskedFor()
    {
        using GifPaste::Form;
        QVERIFY(GifPaste::matches(Form::Gif, tinyGif));
        QVERIFY(GifPaste::matches(Form::Gif, QByteArrayLiteral("GIF87a...")));
        QVERIFY(!GifPaste::matches(Form::Gif, QByteArrayLiteral("<html>not found</html>")));
        QVERIFY(!GifPaste::matches(Form::Gif, QByteArray()));
        QVERIFY(GifPaste::matches(Form::Video, tinyVideo));
        QVERIFY(!GifPaste::matches(Form::Video, tinyGif));
        QVERIFY(!GifPaste::matches(Form::Gif, tinyVideo));
        QVERIFY(!GifPaste::matches(Form::Link, tinyGif));
    }

    void thePreferredFormIsPlainEnterAndTheOthersFollowInOrder()
    {
        using GifPaste::Form;
        QCOMPARE(GifPaste::formOrder(Form::Gif), (QList<Form>{Form::Gif, Form::Video, Form::Link}));
        QCOMPARE(GifPaste::formOrder(Form::Video), (QList<Form>{Form::Video, Form::Gif, Form::Link}));
        QCOMPARE(GifPaste::formOrder(Form::Link), (QList<Form>{Form::Link, Form::Gif, Form::Video}));

        QCOMPARE(GifPaste::formFor(Form::Video, Qt::NoModifier), Form::Video);
        QCOMPARE(GifPaste::formFor(Form::Video, Qt::ShiftModifier), Form::Gif);
        QCOMPARE(GifPaste::formFor(Form::Video, Qt::ControlModifier), Form::Link);
        QCOMPARE(GifPaste::formFor(Form::Gif, Qt::ShiftModifier | Qt::KeypadModifier), Form::Video);
    }

    void formNamesRoundTripAndUnknownOnesMeanGif()
    {
        using GifPaste::Form;
        for (const Form form : {Form::Gif, Form::Video, Form::Link}) {
            QCOMPARE(GifPaste::formFromName(GifPaste::formName(form)), form);
        }
        QCOMPARE(GifPaste::formName(Form::Video), QStringLiteral("video"));
        QCOMPARE(GifPaste::formFromName(QStringLiteral("hologram")), Form::Gif);
    }

    void storingAGifKeepsOnlyTheNewestOne()
    {
        QTemporaryDir dir;
        const QString folder = dir.filePath(QStringLiteral("made/on/demand"));
        const auto first = GifPaste::store(folder, QStringLiteral("first"), GifPaste::Form::Gif, tinyGif);
        QVERIFY(first);
        const auto second = GifPaste::store(folder, QStringLiteral("second"), GifPaste::Form::Video, tinyVideo);
        QVERIFY(second);

        QVERIFY(!QFile::exists(*first));
        QCOMPARE(QDir(folder).entryList(QDir::Files), QStringList{QStringLiteral("second.mp4")});
        QFile stored(*second);
        QVERIFY(stored.open(QIODevice::ReadOnly));
        QCOMPARE(stored.readAll(), tinyVideo);

        GifPaste::clear(folder);
        QVERIFY(QDir(folder).entryList(QDir::Files).isEmpty());
    }

    void storingWhereNothingCanBeWrittenFails()
    {
        QTemporaryDir dir;
        const QString blocker = dir.filePath(QStringLiteral("a-file"));
        touch(blocker);
        QVERIFY(!GifPaste::store(blocker + QStringLiteral("/below"), QStringLiteral("x"), GifPaste::Form::Gif, tinyGif));
    }

    void aFetchedGifPastesLikeALocalAnimatedFile()
    {
        QTemporaryDir dir;
        OneBodyServer server(tinyGif);
        GifFetcher fetcher(dir.path());
        QSignalSpy fetched(&fetcher, &GifFetcher::fetched);
        QSignalSpy failed(&fetcher, &GifFetcher::failed);

        fetcher.fetch(server.url(), QStringLiteral("happy-cat"), GifPaste::Form::Gif);
        QVERIFY(fetcher.isBusy());
        QVERIFY(fetched.wait(5000));
        QVERIFY(!fetcher.isBusy());
        QVERIFY(failed.isEmpty());

        const QString path = fetched.first().first().toString();
        QCOMPARE(path, dir.filePath(QStringLiteral("happy-cat.gif")));
        const auto mime = ClipboardPayload::build({path, {}, MediaKind::Animated, {}, {}, {}}, ClipboardPayload::Form::Auto);
        QCOMPARE(mime->urls(), QList<QUrl>{QUrl::fromLocalFile(path)});
        QVERIFY(!mime->hasImage());
    }

    void aFetchedVideoIsStoredAsAVideoFile()
    {
        QTemporaryDir dir;
        OneBodyServer server(tinyVideo);
        GifFetcher fetcher(dir.path());
        QSignalSpy fetched(&fetcher, &GifFetcher::fetched);

        fetcher.fetch(server.url(), QStringLiteral("happy-cat"), GifPaste::Form::Video);
        QVERIFY(fetched.wait(5000));
        QCOMPARE(fetched.first().first().toString(), dir.filePath(QStringLiteral("happy-cat.mp4")));
    }

    void aGifWhereAVideoWasAskedForFails()
    {
        QTemporaryDir dir;
        OneBodyServer server(tinyGif);
        GifFetcher fetcher(dir.path());
        QSignalSpy failed(&fetcher, &GifFetcher::failed);

        fetcher.fetch(server.url(), QStringLiteral("mislabelled"), GifPaste::Form::Video);
        QVERIFY(failed.wait(5000));
        QVERIFY(QDir(dir.path()).entryList(QDir::Files).isEmpty());
    }

    void aDownloadOverTheSizeLimitFailsAndLeavesNoFile()
    {
        QTemporaryDir dir;
        OneBodyServer server(QByteArrayLiteral("GIF89a") + QByteArray(4096, 'x'));
        GifFetcher fetcher(dir.path(), {1024, 5s});
        QSignalSpy fetched(&fetcher, &GifFetcher::fetched);
        QSignalSpy failed(&fetcher, &GifFetcher::failed);

        fetcher.fetch(server.url(), QStringLiteral("huge"), GifPaste::Form::Gif);
        QVERIFY(failed.wait(5000));
        QVERIFY(fetched.isEmpty());
        QVERIFY(!fetcher.isBusy());
        QVERIFY(QDir(dir.path()).entryList(QDir::Files).isEmpty());
    }

    void aDownloadThatIsNotAGifFails()
    {
        QTemporaryDir dir;
        OneBodyServer server(QByteArrayLiteral("<html>blocked</html>"));
        GifFetcher fetcher(dir.path());
        QSignalSpy failed(&fetcher, &GifFetcher::failed);

        fetcher.fetch(server.url(), QStringLiteral("page"), GifPaste::Form::Gif);
        QVERIFY(failed.wait(5000));
        QVERIFY(QDir(dir.path()).entryList(QDir::Files).isEmpty());
    }

    void aRefusedDownloadReportsItsHttpStatus()
    {
        QTemporaryDir dir;
        OneBodyServer server(QByteArrayLiteral("gone"), QByteArrayLiteral("404 Not Found"));
        GifFetcher fetcher(dir.path());
        QSignalSpy failed(&fetcher, &GifFetcher::failed);

        fetcher.fetch(server.url(), QStringLiteral("gone"), GifPaste::Form::Gif);
        QVERIFY(failed.wait(5000));
        QVERIFY(failed.first().first().toString().contains(QStringLiteral("404")));
    }

    void aDownloadSlowerThanTheTimeLimitFails()
    {
        QTemporaryDir dir;
        QTcpServer silent;
        QVERIFY(silent.listen(QHostAddress::LocalHost));
        GifFetcher fetcher(dir.path(), {1024, 200ms});
        QSignalSpy failed(&fetcher, &GifFetcher::failed);

        fetcher.fetch(QUrl(QStringLiteral("http://127.0.0.1:%1/slow.gif").arg(silent.serverPort())), QStringLiteral("slow"), GifPaste::Form::Gif);
        QVERIFY(failed.wait(5000));
        QVERIFY(!fetcher.isBusy());
    }

    void aCancelledDownloadReportsNothing()
    {
        QTemporaryDir dir;
        OneBodyServer server(tinyGif);
        GifFetcher fetcher(dir.path());
        QSignalSpy fetched(&fetcher, &GifFetcher::fetched);
        QSignalSpy failed(&fetcher, &GifFetcher::failed);

        fetcher.fetch(server.url(), QStringLiteral("unwanted"), GifPaste::Form::Gif);
        fetcher.cancel();
        QVERIFY(!fetcher.isBusy());
        QTest::qWait(300);
        QVERIFY(fetched.isEmpty());
        QVERIFY(failed.isEmpty());
    }
};

QTEST_GUILESS_MAIN(CoreTest)
#include "test_core.moc"
