#include "playlist/PlaylistParser.h"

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
        QVERIFY(PlaylistParser::writeFile(path, items));

        const auto reloaded = PlaylistParser::parseFile(path);
        QCOMPARE(reloaded.size(), 2);
        QCOMPARE(reloaded[0].title, items[0].title);
        QCOMPARE(reloaded[1].source, items[1].source);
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
        QVERIFY(PlaylistParser::writeFile(path, items));

        const auto reloaded = PlaylistParser::parseFile(path);
        QCOMPARE(reloaded.size(), 2);
        QCOMPARE(reloaded[0].title, QStringLiteral("First Track"));
        QCOMPARE(reloaded[1].source, QStringLiteral("http://radio.example.org/stream"));
    }

    void testExtensionDetection() {
        QVERIFY(PlaylistParser::isPlaylistExtension(QStringLiteral("foo.m3u")));
        QVERIFY(PlaylistParser::isPlaylistExtension(QStringLiteral("foo.M3U8")));
        QVERIFY(PlaylistParser::isPlaylistExtension(QStringLiteral("foo.pls")));
        QVERIFY(!PlaylistParser::isPlaylistExtension(QStringLiteral("video.mkv")));
    }
};

QTEST_MAIN(TestPlaylistParser)
#include "test_playlist_parser.moc"
