#include "app/SourcePrivacy.h"
#include "engine/AudioSpectrumExtractor.h"
#include "engine/MediaConverter.h"
#include "engine/MpvPlayerEngine.h"
#include "platform/MediaSessionBridge.h"
#include "settings/AppSettings.h"
#include "settings/AppUpdater.h"
#include "settings/ResumeHistoryStore.h"
#include "settings/ShortcutManager.h"
#include "settings/ThemeManager.h"

#include <QCryptographicHash>
#include <QDir>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <clocale>
#include <cmath>
#include <vector>

#ifndef MEMIPLAYER_SOURCE_DIR
#define MEMIPLAYER_SOURCE_DIR "."
#endif

using namespace memi::settings;
using namespace memi::engine;

class TestSettingsResume : public QObject {
    Q_OBJECT

  private slots:
    void testAppSettingsPersistence() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString ini = tmp.filePath(QStringLiteral("settings.ini"));

        {
            AppSettings defaults(tmp.filePath(QStringLiteral("defaults.ini")));
            QCOMPARE(defaults.language(), AppLanguage::English);
            QCOMPARE(defaults.iconStyle(), AppIconStyle::LineArt);
            QCOMPARE(defaults.volumeOsdPosition(), VolumeOsdPosition::TopRight);
            QVERIFY(defaults.rememberTrackPreferencesEnabled());
            QCOMPARE(AppSettings::iconResourcePath(AppIconStyle::LineArt),
                     QStringLiteral(":/icons/memiplayer_lineout.svg"));
            QCOMPARE(AppSettings::iconResourcePath(AppIconStyle::NeonGlow),
                     QStringLiteral(":/icons/memiplayer_glow.png"));
        }

        {
            AppSettings s(ini);
            s.setTheme(ThemeMode::Light);
            s.setThemePreset(ThemePreset::SakuraBlossom);
            s.setLayoutMode(UiLayoutMode::Centered);
            s.setIconStyle(AppIconStyle::NeonGlow);
            s.setLanguage(AppLanguage::Polish);
            s.setVolume(85);
            s.setVolumeOsdPosition(VolumeOsdPosition::BottomLeft);
            s.setSpeed(1.5);
            s.setHwAccelMode(HwAccelMode::Vaapi);
            s.setLibraryFolders(
                {tmp.filePath(QStringLiteral("Music")), tmp.filePath(QStringLiteral("Videos"))});
            s.addPlaybackBookmark(QStringLiteral("/v/movie.mkv"),
                                  {95.5, QStringLiteral("Favorite scene")});
            s.setRememberTrackPreferencesEnabled(false);
            MediaTrackPreferences trackPreferences;
            trackPreferences.audio.configured = true;
            trackPreferences.audio.language = QStringLiteral("eng");
            trackPreferences.audio.title = QStringLiteral("English 5.1");
            trackPreferences.audio.codec = QStringLiteral("aac");
            trackPreferences.audio.ordinal = 1;
            trackPreferences.subtitle.configured = true;
            trackPreferences.subtitle.disabled = true;
            s.setTrackPreferencesForFolder(QStringLiteral("/v/series"), trackPreferences);

            VideoFilterSettings vf;
            vf.brightness = 12;
            vf.contrast = -5;
            vf.deinterlace = true;
            vf.aspectRatio = AspectRatio::Ratio16_9;
            vf.rotationDeg = 90;
            vf.zoomPercent = 35;
            vf.toneMapping = ToneMappingMode::Bt2390;
            s.setVideoFilters(vf);

            AudioEqualizerSettings eq;
            eq.enabled = true;
            eq.normalize = true;
            eq.normMode = AudioNormMode::LoudnormEbuR128;
            eq.replayGain = ReplayGainMode::Album;
            eq.compressorEnabled = true;
            eq.compressorStrength = 75;
            eq.bandGainsDb[0] = 4.5;
            s.setAudioEqualizer(eq);
            s.sync();
        }

        AppSettings reloaded(ini);
        QCOMPARE(reloaded.themePreset(), ThemePreset::SakuraBlossom);
        QCOMPARE(reloaded.theme(), ThemeMode::Dark);
        QCOMPARE(reloaded.layoutMode(), UiLayoutMode::Centered);
        QCOMPARE(reloaded.iconStyle(), AppIconStyle::NeonGlow);
        QCOMPARE(reloaded.language(), AppLanguage::Polish);
        QCOMPARE(reloaded.volume(), 85);
        QCOMPARE(reloaded.volumeOsdPosition(), VolumeOsdPosition::BottomLeft);
        QCOMPARE(reloaded.speed(), 1.5);
        QCOMPARE(reloaded.hwAccelMode(), HwAccelMode::Vaapi);
        QCOMPARE(reloaded.libraryFolders(), QStringList({tmp.filePath(QStringLiteral("Music")),
                                                         tmp.filePath(QStringLiteral("Videos"))}));
        QVERIFY(!reloaded.rememberTrackPreferencesEnabled());
        const MediaTrackPreferences trackPreferences =
            reloaded.trackPreferencesForFolder(QStringLiteral("/v/series"));
        QVERIFY(trackPreferences.audio.configured);
        QCOMPARE(trackPreferences.audio.language, QStringLiteral("eng"));
        QCOMPARE(trackPreferences.audio.title, QStringLiteral("English 5.1"));
        QCOMPARE(trackPreferences.audio.codec, QStringLiteral("aac"));
        QCOMPARE(trackPreferences.audio.ordinal, 1);
        QVERIFY(trackPreferences.subtitle.configured);
        QVERIFY(trackPreferences.subtitle.disabled);
        QVERIFY(!reloaded.trackPreferencesForFolder(QStringLiteral("/v/other")).audio.configured);
        const QList<PlaybackBookmark> bookmarks =
            reloaded.playbackBookmarks(QStringLiteral("/v/movie.mkv"));
        QCOMPARE(bookmarks.size(), 1);
        QCOMPARE(bookmarks.first().positionSeconds, 95.5);
        QCOMPARE(bookmarks.first().label, QStringLiteral("Favorite scene"));
        QVERIFY(reloaded.playbackBookmarks(QStringLiteral("/v/other.mkv")).isEmpty());
        QCOMPARE(reloaded.videoFilters().brightness, 12);
        QCOMPARE(reloaded.videoFilters().deinterlace, true);
        QCOMPARE(reloaded.videoFilters().aspectRatio, AspectRatio::Ratio16_9);
        QCOMPARE(reloaded.videoFilters().rotationDeg, 90);
        QCOMPARE(reloaded.videoFilters().zoomPercent, 35);
        QCOMPARE(reloaded.videoFilters().toneMapping, ToneMappingMode::Bt2390);
        QCOMPARE(reloaded.audioEqualizer().enabled, true);
        QCOMPARE(reloaded.audioEqualizer().normalize, true);
        QCOMPARE(reloaded.audioEqualizer().normMode, AudioNormMode::LoudnormEbuR128);
        QCOMPARE(reloaded.audioEqualizer().replayGain, ReplayGainMode::Album);
        QCOMPARE(reloaded.audioEqualizer().compressorEnabled, true);
        QCOMPARE(reloaded.audioEqualizer().compressorStrength, 75);
        QCOMPARE(reloaded.audioEqualizer().bandGainsDb[0], 4.5);

        AppSettings serviceSettings(tmp.filePath(QStringLiteral("services.ini")));
        serviceSettings.setJellyfinServerUrl(
            QStringLiteral("http://user:password@media.example:8096/jellyfin?api_key=secret#frag"));
        serviceSettings.setNavidromeServerUrl(QStringLiteral("https://music.example:4533"));
        QCOMPARE(serviceSettings.jellyfinServerUrl(),
                 QStringLiteral("http://media.example:8096/jellyfin"));
        QCOMPARE(serviceSettings.navidromeServerUrl(),
                 QStringLiteral("https://music.example:4533"));
        serviceSettings.addRecentFile(
            QStringLiteral("https://media.example/Items/1/Download?api_key=secret"));
        QVERIFY(serviceSettings.recentFiles().isEmpty());
    }

    void testResumeHistoryStore() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString json = tmp.filePath(QStringLiteral("resume.json"));

        {
            ResumeHistoryStore store(json);
            store.recordPosition(QStringLiteral("/v/too_early.mp4"), 2.0, 100.0);
            store.recordPosition(QStringLiteral("/v/middle.mkv"), 120.5, 600.0);
            store.recordPosition(QStringLiteral("/v/finished.mkv"), 590.0, 600.0);
            store.recordPosition(
                QStringLiteral("https://media.example/Items/1/Download?api_key=secret"), 120.5,
                600.0);
            QVERIFY(memi::app::sourceContainsCredentials(
                QStringLiteral("https://music.example/rest/stream.view?id=1&t=secret&s=salt")));
            QVERIFY(store.save());
        }

        ResumeHistoryStore reloaded(json);
        QCOMPARE(reloaded.savedPosition(QStringLiteral("/v/too_early.mp4")), 0.0);
        QCOMPARE(reloaded.savedPosition(QStringLiteral("/v/middle.mkv")), 120.5);
        QCOMPARE(reloaded.savedPosition(QStringLiteral("/v/finished.mkv")), 0.0);
        QCOMPARE(reloaded.savedPosition(
                     QStringLiteral("https://media.example/Items/1/Download?api_key=secret")),
                 0.0);
    }

    void testShortcutManager() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString ini = tmp.filePath(QStringLiteral("sc.ini"));

        ShortcutManager mgr(ini);
        QCOMPARE(mgr.shortcut(QStringLiteral("play_pause")), QKeySequence(Qt::Key_Space));
        QCOMPARE(mgr.shortcut(QStringLiteral("volume_up")), QKeySequence(Qt::Key_Up));
        QCOMPARE(mgr.shortcut(QStringLiteral("volume_down")), QKeySequence(Qt::Key_Down));
        QCOMPARE(mgr.shortcut(QStringLiteral("seek_backward")), QKeySequence(Qt::Key_Left));
        QCOMPARE(mgr.shortcut(QStringLiteral("seek_forward")), QKeySequence(Qt::Key_Right));
        QCOMPARE(mgr.shortcut(QStringLiteral("seek_backward_short")),
                 QKeySequence(Qt::SHIFT | Qt::Key_Left));
        QCOMPARE(mgr.shortcut(QStringLiteral("seek_forward_short")),
                 QKeySequence(Qt::SHIFT | Qt::Key_Right));
        mgr.setShortcut(QStringLiteral("play_pause"), QKeySequence(Qt::Key_P));
        QCOMPARE(mgr.shortcut(QStringLiteral("play_pause")), QKeySequence(Qt::Key_P));

        mgr.resetToDefaults();
        QCOMPARE(mgr.shortcut(QStringLiteral("play_pause")), QKeySequence(Qt::Key_Space));
    }

    void testAppUpdaterHelpers() {
        using memi::settings::AppUpdater;
        using memi::settings::InstallKind;
        using memi::settings::UpdateChannel;

        const QString home = QDir(QDir::rootPath()).filePath(QStringLiteral("home/tester"));
        const QString stableAppImage =
            QDir(home).filePath(QStringLiteral(".local/share/memiplayer/memiplayer.AppImage"));
        const QString devAppImage =
            QDir(home).filePath(QStringLiteral(".local/share/memiplayer-dev/"
                                               "memiplayer-dev.AppImage"));
        QCOMPARE(AppUpdater::classifyInstall(stableAppImage, home, true, false),
                 InstallKind::AppImageManaged);
        QCOMPARE(AppUpdater::classifyInstall(devAppImage, home, true, true),
                 InstallKind::AppImageManaged);
        QCOMPARE(
            AppUpdater::classifyInstall(QStringLiteral("/tmp/other.AppImage"), home, true, false),
            InstallKind::AppImageOther);
        QCOMPARE(AppUpdater::classifyInstall({}, home, false, false), InstallKind::System);
        QCOMPARE(AppUpdater::classifyInstall({}, home, false, true), InstallKind::DevRun);

        QCOMPARE(AppUpdater::effectiveChannel(QStringLiteral("dev"), QStringLiteral("stable")),
                 UpdateChannel::Dev);
        QCOMPARE(AppUpdater::effectiveChannel({}, QStringLiteral("stable")), UpdateChannel::Stable);

        QVERIFY(AppUpdater::canSelfInstall(InstallKind::AppImageManaged, UpdateChannel::Stable));
        QVERIFY(AppUpdater::canSelfInstall(InstallKind::DevRun, UpdateChannel::Dev));
        QVERIFY(!AppUpdater::canSelfInstall(InstallKind::System, UpdateChannel::Stable));

        QCOMPARE(AppUpdater::compareSemver(QStringLiteral("1.0.0"), QStringLiteral("v1.0.1")), -1);
        QCOMPARE(AppUpdater::compareSemver(QStringLiteral("1.2.0-dev"), QStringLiteral("1.2.0")),
                 0);
        QCOMPARE(
            AppUpdater::digestSha256(QStringLiteral(
                "sha256:0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef")),
            QStringLiteral("0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"));
        QCOMPARE(
            AppUpdater::parseSha256Sums(
                QStringLiteral("deadbeef  other\n"
                               "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef  "
                               "MeMiPlayer-dev-x86_64.AppImage\n"),
                QStringLiteral("MeMiPlayer-dev-x86_64.AppImage")),
            QStringLiteral("0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"));

        QVERIFY(AppUpdater::commitsMatch(QStringLiteral("2a0cb64f1234567890"),
                                         QStringLiteral("2a0cb64")));
        QCOMPARE(AppUpdater::extractCommitFromNotes(
                     QStringLiteral("- **Commit**: `2a0cb64f1234567890`\n- **Tag**: `dev-build`")),
                 QStringLiteral("2a0cb64f1234567890"));
        QVERIFY(AppUpdater::validateGithubHttpsUrl(
            QStringLiteral("https://github.com/Das-Letzte-Kemonomimi/MeMiPlayer/releases")));
        QVERIFY(!AppUpdater::validateGithubHttpsUrl(QStringLiteral("http://github.com/test")));
        QVERIFY(!AppUpdater::validateGithubHttpsUrl(QStringLiteral("https://evil.example.com/a")));

        const QString changelogPath = QStringLiteral(MEMIPLAYER_SOURCE_DIR "/data/changelog.json");
        const auto stableEntries =
            AppUpdater::loadChangelog(changelogPath, false, memi::settings::AppLanguage::Polish);
        QVERIFY(!stableEntries.isEmpty());
        QVERIFY(!stableEntries.first().version.isEmpty());
        QVERIFY(!stableEntries.first().codename.isEmpty());
        for (const auto& entry : stableEntries) {
            QVERIFY(!entry.isDev);
        }
        const auto devEntries =
            AppUpdater::loadChangelog(changelogPath, true, memi::settings::AppLanguage::English);
        QVERIFY(devEntries.size() >= stableEntries.size());
        QCOMPARE(devEntries.first().author, QStringLiteral("Das Letzte Kemonomimi"));
        QVERIFY(!devEntries.first().changed.isEmpty());

        QTemporaryDir elfTmp;
        QVERIFY(elfTmp.isValid());
        const QString goodElf = elfTmp.filePath(QStringLiteral("good.AppImage"));
        {
            QFile f(goodElf);
            QVERIFY(f.open(QIODevice::WriteOnly));
            const char bytes[] = {'\x7f', 'E', 'L', 'F', 2, 1, 1, 0};
            f.write(bytes, sizeof(bytes));
        }
        QVERIFY(AppUpdater::looksLikeElfAppImage(goodElf));
        const QString badElf = elfTmp.filePath(QStringLiteral("bad.AppImage"));
        {
            QFile f(badElf);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("NOTELF");
        }
        QVERIFY(!AppUpdater::looksLikeElfAppImage(badElf));

        const QByteArray samplePayload("memiplayer-test");
        const QString sampleHash = QString::fromLatin1(
            QCryptographicHash::hash(samplePayload, QCryptographicHash::Sha256).toHex());
        QVERIFY(AppUpdater::verifyPayloadSha256(samplePayload, sampleHash));
        QVERIFY(!AppUpdater::verifyPayloadSha256(samplePayload, {}));
        QVERIFY(!AppUpdater::verifyPayloadSha256(samplePayload, QStringLiteral("deadbeef")));
    }

    void testEngineHelpersAndFft() {
        QCOMPARE(MpvPlayerEngine::hwAccelToMpvString(HwAccelMode::VideoToolbox),
                 QStringLiteral("videotoolbox"));
        QCOMPARE(MpvPlayerEngine::hwAccelToMpvString(HwAccelMode::D3d11va),
                 QStringLiteral("d3d11va"));
        QCOMPARE(aspectRatioFromString(u"21:9"), AspectRatio::Ratio21_9);
        QCOMPARE(aspectRatioToString(AspectRatio::Ratio4_3), QStringLiteral("4:3"));
        QCOMPARE(trackTypeFromString(u"sub"), TrackType::Subtitle);

        AudioEqualizerSettings eq;
        eq.enabled = true;
        eq.normalize = true;
        eq.bandGainsDb[0] = 6.0;
        const QString filter = MpvPlayerEngine::buildEqualizerFilterString(eq);
        QVERIFY(filter.contains(QStringLiteral("equalizer=f=31")));
        QVERIFY(filter.contains(QStringLiteral("dynaudnorm")));

        eq.normMode = AudioNormMode::LoudnormEbuR128;
        eq.compressorEnabled = true;
        eq.compressorStrength = 80;
        const QString richFilter = MpvPlayerEngine::buildEqualizerFilterString(eq);
        QVERIFY(richFilter.contains(QStringLiteral("@eq:lavfi=")));
        QVERIFY(richFilter.contains(QStringLiteral("@comp:lavfi=[acompressor=")));
        QVERIFY(richFilter.contains(QStringLiteral("@norm:lavfi=[loudnorm=")));
        QCOMPARE(MpvPlayerEngine::replayGainToMpvString(ReplayGainMode::Track),
                 QStringLiteral("track"));
        QCOMPARE(MpvPlayerEngine::replayGainToMpvString(ReplayGainMode::Album),
                 QStringLiteral("album"));
        QCOMPARE(MpvPlayerEngine::toneMappingToMpvString(ToneMappingMode::Bt2390),
                 QStringLiteral("bt.2390"));
        QCOMPARE(MpvPlayerEngine::toneMappingToMpvString(ToneMappingMode::Hable),
                 QStringLiteral("hable"));
        QCOMPARE(MpvPlayerEngine::zoomPercentToMpvLog2(0), 0.0);
        QCOMPARE(MpvPlayerEngine::zoomPercentToMpvLog2(100), 1.0);

        QCOMPARE(MediaConverter::allFormats().size(), 15);
        QCOMPARE(MediaConverter::specFor(ConvertFormat::FlacAudio).extension,
                 QStringLiteral("flac"));
        QCOMPARE(MediaConverter::replaceExtension(QStringLiteral("/tmp/video.mp4"),
                                                  QStringLiteral("opus")),
                 QStringLiteral("/tmp/video.opus"));

        const QStringList args = MediaConverter::buildFfmpegArgs(
            QStringLiteral("in.mkv"), QStringLiteral("out.mp4"), ConvertFormat::Mp4Copy);
        QVERIFY(args.contains(QStringLiteral("-nostdin")));
        QVERIFY(args.contains(QStringLiteral("copy")));

        const QStringList hevcArgs =
            MediaConverter::buildFfmpegArgs(QStringLiteral("in.mkv"), QStringLiteral("out.mp4"),
                                            ConvertFormat::Mp4Hevc, ConvertQuality::High);
        QVERIFY(hevcArgs.contains(QStringLiteral("libx265")));

        const QStringList av1Args =
            MediaConverter::buildFfmpegArgs(QStringLiteral("in.mkv"), QStringLiteral("out.mkv"),
                                            ConvertFormat::MkvAv1, ConvertQuality::Fast);
        QVERIFY(av1Args.contains(QStringLiteral("libsvtav1")));

        const QStringList opusArgs =
            MediaConverter::buildFfmpegArgs(QStringLiteral("in.mkv"), QStringLiteral("out.opus"),
                                            ConvertFormat::OpusAudio, ConvertQuality::High);
        QVERIFY(opusArgs.contains(QStringLiteral("libopus")));
        QVERIFY(opusArgs.contains(QStringLiteral("-vn")));

        const QStringList gifArgs = MediaConverter::buildFfmpegArgs(
            QStringLiteral("in.mp4"), QStringLiteral("out.gif"), ConvertFormat::GifAnim);
        QVERIFY(gifArgs.join(QLatin1Char(' ')).contains(QStringLiteral("paletteuse")));

        const QStringList trimArgs = MediaConverter::buildFfmpegArgs(
            QStringLiteral("in.mp4"), QStringLiteral("clip.mp4"), ConvertFormat::Mp4Copy,
            ConvertQuality::Balanced, 12.5, 22.5);
        QVERIFY(trimArgs.contains(QStringLiteral("-ss")));
        QVERIFY(trimArgs.contains(QStringLiteral("12.500")));
        QVERIFY(trimArgs.contains(QStringLiteral("-t")));
        QVERIFY(trimArgs.contains(QStringLiteral("10.000")));

        const auto& themes = ThemeManager::availableThemes();
        QCOMPARE(themes.size(), 6);
        for (const auto& t : themes) {
            const QString qss = ThemeManager::styleSheetFor(t.id);
            QVERIFY(!qss.isEmpty());
            QVERIFY(!qss.contains(QStringLiteral("{{")));
        }
        QVERIFY(MediaConverter::buildFfmpegArgs(QStringLiteral("in.flac"),
                                                QStringLiteral("out.wav"), ConvertFormat::WavAudio)
                    .contains(QStringLiteral("pcm_s16le")));
        QVERIFY(MediaConverter::buildFfmpegArgs(QStringLiteral("in.flac"),
                                                QStringLiteral("out.m4a"), ConvertFormat::AlacAudio)
                    .contains(QStringLiteral("alac")));

        QCOMPARE(MediaConverter::parseFfmpegTimeSeconds(
                     QStringLiteral("frame=12 time=00:01:15.50 bitrate=1200kbits/s")),
                 75.5);

        const auto emptyBands = AudioSpectrumExtractor::computeFftBands({});
        QCOMPARE(emptyBands[0], 0.0f);

        std::vector<float> sine(AudioSpectrumExtractor::kFftSize, 0.0f);
        for (int i = 0; i < AudioSpectrumExtractor::kFftSize; ++i) {
            sine[static_cast<size_t>(i)] =
                std::sin(2.0f * 3.14159265f * 1000.0f * static_cast<float>(i) /
                         static_cast<float>(AudioSpectrumExtractor::kSampleRate));
        }
        const auto bands = AudioSpectrumExtractor::computeFftBands(sine);
        float maxVal = 0.0f;
        for (float v : bands) {
            maxVal = (std::max)(maxVal, v);
        }
        QVERIFY(maxVal > 0.3f);

        std::setlocale(LC_NUMERIC, "C");
        MpvPlayerEngine engine;
        QVERIFY(engine.isInitialized());
        QVERIFY(!engine.supportedDecoders().isEmpty());
        QVERIFY(!engine.supportedDemuxers().isEmpty());

        QCOMPARE(memi::platform::MediaSessionBridge::mprisPlaybackStatus(PlaybackState::Playing),
                 QStringLiteral("Playing"));
        QCOMPARE(memi::platform::MediaSessionBridge::mprisPlaybackStatus(PlaybackState::Paused),
                 QStringLiteral("Paused"));
        QCOMPARE(memi::platform::MediaSessionBridge::mprisPlaybackStatus(PlaybackState::Stopped),
                 QStringLiteral("Stopped"));
        QCOMPARE(
            memi::platform::MediaSessionBridge::mprisLoopStatus(memi::playlist::RepeatMode::All),
            QStringLiteral("Playlist"));
        QCOMPARE(memi::platform::MediaSessionBridge::repeatModeFromMpris(QStringLiteral("Track")),
                 memi::playlist::RepeatMode::One);

        memi::platform::MediaSessionState ms;
        ms.title = QStringLiteral("Test Song");
        ms.artist = QStringLiteral("Artist");
        ms.durationSeconds = 123.0;
        const QVariantMap mprisMeta = memi::platform::MediaSessionBridge::buildMprisMetadata(ms);
        QCOMPARE(mprisMeta.value(QStringLiteral("xesam:title")).toString(),
                 QStringLiteral("Test Song"));
        QCOMPARE(mprisMeta.value(QStringLiteral("mpris:length")).toLongLong(), 123000000LL);

        // Verify LICENSE and NOTICE attribution files are present & complete
        const QDir srcRoot(QStringLiteral(MEMIPLAYER_SOURCE_DIR));
        QFile noticeFile(srcRoot.filePath(QStringLiteral("NOTICE")));
        QVERIFY(QFile::exists(srcRoot.filePath(QStringLiteral("LICENSE"))));
        QVERIFY(noticeFile.open(QIODevice::ReadOnly | QIODevice::Text));
        const QString noticeText = QString::fromUtf8(noticeFile.readAll());
        QVERIFY(noticeText.contains(QStringLiteral("Qt 6")));
        QVERIFY(noticeText.contains(QStringLiteral("libmpv")));
        QVERIFY(noticeText.contains(QStringLiteral("FFmpeg")));
        QVERIFY(noticeText.contains(QStringLiteral("yt-dlp")));
    }
};

QTEST_MAIN(TestSettingsResume)
#include "test_settings_resume.moc"
