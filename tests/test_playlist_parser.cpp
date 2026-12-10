#include "playlist/PlaylistParser.h"

#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

using namespace memi::playlist;

class TestPlaylistParser : public QObject {
    Q_OBJECT

  private slots:
    void testM3uParseAndRoundTrip() {
        const QString raw = QStringLiteral("#EXTM3U\n"
                                           "#EXTINF:125,Zażółć gęślą jaźń\n"
                                           "movies/clip.mkv\n"
                                           "#EXTINF:-1,Live Stream\n"
                                           "https://example.com/live/stream.m3u8\n");

        const auto items = PlaylistParser::parseContent(raw, QStringLiteral("/media"));
        QCOMPARE(items.size(), 2);
        QCOMPARE(items[0].title, QStringLiteral("Zażółć gęślą jaźń"));
        QCOMPARE(items[0].durationSeconds, 125.0);
        QCOMPARE(items[0].source, QStringLiteral("/media/movies/clip.mkv"));
        QVERIFY(!items[0].isNetworkStream);

        QCOMPARE(items[1].title, QStringLiteral("Live Stream"));
        QVERIFY(items[1].isNetworkStream);

        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("test.m3u8"));
        const auto writeRes = PlaylistParser::writeFile(path, items);
        QVERIFY(writeRes.ok);

        const auto reloaded = PlaylistParser::parseFile(path);
        QVERIFY(reloaded.isOk());
        QCOMPARE(reloaded.items.size(), 2);
        QCOMPARE(reloaded.items[0].title, items[0].title);
        QCOMPARE(reloaded.items[1].source, items[1].source);
    }

    void testPlsParseAndRoundTrip() {
        const QString raw = QStringLiteral("[playlist]\n"
                                           "File1=track1.flac\n"
                                           "Title1=First Track\n"
                                           "Length1=240\n"
                                           "File2=http://radio.example.org/stream\n"
                                           "Title2=Web Radio\n"
                                           "Length2=-1\n"
                                           "NumberOfEntries=2\n"
                                           "Version=2\n");

        const auto items = PlaylistParser::parseContent(raw, QStringLiteral("/music"));
        QCOMPARE(items.size(), 2);
        QCOMPARE(items[0].source, QStringLiteral("/music/track1.flac"));
        QCOMPARE(items[0].title, QStringLiteral("First Track"));
        QCOMPARE(items[0].durationSeconds, 240.0);
        QVERIFY(items[1].isNetworkStream);

        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("test.pls"));
        QVERIFY(PlaylistParser::writeFile(path, items).ok);

        const auto reloaded = PlaylistParser::parseFile(path);
        QVERIFY(reloaded.isOk());
        QCOMPARE(reloaded.items.size(), 2);
        QCOMPARE(reloaded.items[0].title, QStringLiteral("First Track"));
        QCOMPARE(reloaded.items[1].source, QStringLiteral("http://radio.example.org/stream"));
    }

    void testAuthenticatedUrlsAreNotWritten() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString path = tmp.filePath(QStringLiteral("private.m3u8"));
        const QList<MediaItem> items{
            MediaItem::fromSource(
                QStringLiteral("https://media.example/Videos/1/stream?api_key=private-token"),
                QStringLiteral("Private video")),
        };

        const PlaylistWriteResult result = PlaylistParser::writeFile(path, items);
        QVERIFY(!result.ok);
        QVERIFY(result.error.contains(QStringLiteral("credentials"), Qt::CaseInsensitive));
        QVERIFY(!QFile::exists(path));
    }

    void testExtensionDetection() {
        QVERIFY(PlaylistParser::isPlaylistExtension(QStringLiteral("foo.m3u")));
        QVERIFY(PlaylistParser::isPlaylistExtension(QStringLiteral("foo.M3U8")));
        QVERIFY(PlaylistParser::isPlaylistExtension(QStringLiteral("foo.pls")));
        QVERIFY(PlaylistParser::isPlaylistExtension(QStringLiteral("foo.xspf")));
        QVERIFY(PlaylistParser::isPlaylistExtension(QStringLiteral("album.cue")));
        QVERIFY(PlaylistParser::isPlaylistExtension(QStringLiteral("stream.asx")));
        QVERIFY(PlaylistParser::isPlaylistExtension(QStringLiteral("list.wpl")));
        QVERIFY(!PlaylistParser::isPlaylistExtension(QStringLiteral("video.mkv")));
    }

    void testXspfCueAsxWplAndErrors() {
        const QList<MediaItem> seed = {
            MediaItem::fromSource(QStringLiteral("/music/track.dsf"), QStringLiteral("HiRes"),
                                  180.0),
            MediaItem::fromSource(QStringLiteral("https://stream.example.org/live.ts"),
                                  QStringLiteral("Live"), -1.0),
        };
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString xspfPath = tmp.filePath(QStringLiteral("mix.xspf"));
        QVERIFY(PlaylistParser::writeFile(xspfPath, seed).ok);
        const auto xspfReloaded = PlaylistParser::parseFile(xspfPath);
        QVERIFY(xspfReloaded.isOk());
        QCOMPARE(xspfReloaded.items.size(), 2);
        QCOMPARE(xspfReloaded.items[0].title, QStringLiteral("HiRes"));
        QCOMPARE(xspfReloaded.items[0].durationSeconds, 180.0);

        const QString cue = QStringLiteral("PERFORMER \"Artist\"\n"
                                           "TITLE \"Album\"\n"
                                           "FILE \"album.flac\" WAVE\n"
                                           "  TRACK 01 AUDIO\n"
                                           "    INDEX 01 00:00:00\n");
        const auto cueItems = PlaylistParser::parseContent(cue, QStringLiteral("/rips"));
        QCOMPARE(cueItems.size(), 1);
        QCOMPARE(cueItems[0].source, QStringLiteral("/rips/album.flac"));

        const QString asx =
            QStringLiteral("<asx version=\"3.0\"><entry><ref href=\"clip.wmv\"/></entry></asx>");
        const auto asxItems = PlaylistParser::parseContent(asx, QStringLiteral("/vid"));
        QCOMPARE(asxItems.size(), 1);
        QCOMPARE(asxItems[0].source, QStringLiteral("/vid/clip.wmv"));

        const QString wpl = QStringLiteral("<?wpl version=\"1.0\"?><smil><body><seq><media "
                                           "src=\"song.wma\"/></seq></body></smil>");
        const auto wplItems = PlaylistParser::parseContent(wpl, QStringLiteral("/aud"));
        QCOMPARE(wplItems.size(), 1);
        QCOMPARE(wplItems[0].source, QStringLiteral("/aud/song.wma"));

        const auto missing = PlaylistParser::parseFile(tmp.filePath(QStringLiteral("missing.m3u")));
        QVERIFY(!missing.isOk());
        QVERIFY(!missing.error.isEmpty());
    }
};

QTEST_MAIN(TestPlaylistParser)
#include "test_playlist_parser.moc"
