#include "playlist/PlaylistManager.h"

#include <QtTest>

#include <memory>

using namespace memi::playlist;

class TestPlaylistManager : public QObject {
    Q_OBJECT

  private slots:
    void testAddMoveEnqueueRemove() {
        PlaylistManager mgr;
        QCOMPARE(mgr.addSources(
                     {QStringLiteral("a.mp4"), QStringLiteral("b.mkv"), QStringLiteral("c.flac")},
                     AddBehavior::PlayFirstAdded),
                 3);
        QCOMPARE(mgr.count(), 3);
        QCOMPARE(mgr.currentIndex(), 0);
        QCOMPARE(mgr.currentItem().source, QStringLiteral("a.mp4"));

        mgr.enqueueNext(QStringLiteral("next.mp3"));
        QCOMPARE(mgr.count(), 4);
        QCOMPARE(mgr.model()->itemAt(1).source, QStringLiteral("next.mp3"));

        QVERIFY(mgr.moveItem(3, 1));
        QCOMPARE(mgr.model()->itemAt(1).source, QStringLiteral("c.flac"));

        // Drag & drop reorder simulation via mimeData / dropMimeData
        QVERIFY(mgr.model()->flags(mgr.model()->index(0)).testFlag(Qt::ItemIsDragEnabled));
        QVERIFY(mgr.model()->flags(QModelIndex()).testFlag(Qt::ItemIsDropEnabled));
        std::unique_ptr<QMimeData> mime(mgr.model()->mimeData({mgr.model()->index(0)}));
        QVERIFY(mime != nullptr);
        QVERIFY(!mgr.model()->dropMimeData(mime.get(), Qt::MoveAction, 3, 0, QModelIndex()));
        QCOMPARE(mgr.count(), 4);
        QCOMPARE(mgr.model()->itemAt(2).source, QStringLiteral("a.mp4"));
        QCOMPARE(mgr.currentIndex(), 2);

        QVERIFY(mgr.moveItem(2, 0));
        mgr.removeAt(1);
        QCOMPARE(mgr.count(), 3);
        QCOMPARE(mgr.currentIndex(), 0);
    }

    void testRepeatModes() {
        PlaylistManager mgr;
        mgr.addSources({QStringLiteral("1.mp4"), QStringLiteral("2.mp4")},
                       AddBehavior::PlayFirstAdded);

        QCOMPARE(mgr.repeatMode(), RepeatMode::Off);
        QCOMPARE(mgr.peekNextIndex(AdvanceReason::AutoEndOfFile), 1);
        QCOMPARE(mgr.currentIndex(), 0); // peek does not advance index
        QCOMPARE(mgr.nextIndex(AdvanceReason::AutoEndOfFile), 1);
        QCOMPARE(mgr.peekNextIndex(AdvanceReason::AutoEndOfFile), -1);
        QCOMPARE(mgr.nextIndex(AdvanceReason::AutoEndOfFile), -1);

        mgr.setRepeatMode(RepeatMode::One);
        QCOMPARE(mgr.peekNextIndex(AdvanceReason::AutoEndOfFile), 1);
        QCOMPARE(mgr.nextIndex(AdvanceReason::AutoEndOfFile), 1);

        mgr.setRepeatMode(RepeatMode::All);
        QCOMPARE(mgr.peekNextIndex(AdvanceReason::AutoEndOfFile), 0);
        QCOMPARE(mgr.nextIndex(AdvanceReason::AutoEndOfFile), 0);
        QCOMPARE(mgr.previousIndex(), 1);
    }

    void testAddMediaItemsKeepsFriendlyTitle() {
        PlaylistManager mgr;
        const MediaItem remote = MediaItem::fromSource(
            QStringLiteral("https://media.example/Videos/1/stream?api_key=secret"),
            QStringLiteral("A movie"));
        QCOMPARE(mgr.addMediaItems({remote}, AddBehavior::PlayFirstAdded), 1);
        QCOMPARE(mgr.currentItem().title, QStringLiteral("A movie"));
        QCOMPARE(mgr.currentItem().source, remote.source);
    }

    void testShuffleMaintainsValidRange() {
        PlaylistManager mgr;
        mgr.addSources({QStringLiteral("1.mp3"), QStringLiteral("2.mp3"), QStringLiteral("3.mp3"),
                        QStringLiteral("4.mp3")},
                       AddBehavior::PlayFirstAdded);
        mgr.setShuffleEnabled(true);
        QVERIFY(mgr.isShuffleEnabled());

        QSet<int> visited;
        visited.insert(mgr.currentIndex());
        for (int i = 0; i < 3; ++i) {
            const int nxt = mgr.nextIndex(AdvanceReason::AutoEndOfFile);
            QVERIFY(nxt >= 0 && nxt < 4);
            visited.insert(nxt);
        }
        QCOMPARE(visited.size(), 4);
    }

    void testSupportedMediaExtensions() {
        QVERIFY(PlaylistManager::isSupportedMediaFile(QStringLiteral("movie.mkv")));
        QVERIFY(PlaylistManager::isSupportedMediaFile(QStringLiteral("song.FLAC")));
        QVERIFY(PlaylistManager::isSupportedMediaFile(QStringLiteral("stream.ts")));
        QVERIFY(PlaylistManager::isSupportedMediaFile(QStringLiteral("audio.opus")));
        QVERIFY(PlaylistManager::isSupportedMediaFile(QStringLiteral("master.dsf")));
        QVERIFY(PlaylistManager::isSupportedMediaFile(QStringLiteral("archive.ape")));
        QVERIFY(PlaylistManager::isSupportedMediaFile(QStringLiteral("broadcast.mxf")));
        QVERIFY(PlaylistManager::isSupportedMediaFile(QStringLiteral("disc.iso")));
        QVERIFY(PlaylistManager::isSupportedMediaFile(QStringLiteral("chip.xm")));
        QVERIFY(PlaylistManager::isSupportedMediaFile(QStringLiteral("retro.vgm")));
        QVERIFY(PlaylistManager::isSupportedMediaFile(QStringLiteral("anim.avif")));
        QVERIFY(!PlaylistManager::isSupportedMediaFile(QStringLiteral("notes.txt")));
    }
};

QTEST_MAIN(TestPlaylistManager)
#include "test_playlist_manager.moc"
