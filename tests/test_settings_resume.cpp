#include "engine/AudioSpectrumExtractor.h"
#include "engine/MediaConverter.h"
#include "engine/MpvPlayerEngine.h"
#include "settings/AppSettings.h"
#include "settings/ResumeHistoryStore.h"
#include "settings/ShortcutManager.h"

#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <clocale>
#include <cmath>
#include <vector>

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
            AppSettings s(ini);
            s.setTheme(ThemeMode::Light);
            s.setLanguage(AppLanguage::English);
            s.setVolume(85);
            s.setSpeed(1.5);
            s.setHwAccelMode(HwAccelMode::Vaapi);

            VideoFilterSettings vf;
            vf.brightness = 12;
            vf.contrast = -5;
            vf.deinterlace = true;
            vf.aspectRatio = AspectRatio::Ratio16_9;
            s.setVideoFilters(vf);

            AudioEqualizerSettings eq;
            eq.enabled = true;
            eq.normalize = true;
            eq.bandGainsDb[0] = 4.5;
            s.setAudioEqualizer(eq);
            s.sync();
        }

        AppSettings reloaded(ini);
        QCOMPARE(reloaded.theme(), ThemeMode::Light);
        QCOMPARE(reloaded.language(), AppLanguage::English);
        QCOMPARE(reloaded.volume(), 85);
        QCOMPARE(reloaded.speed(), 1.5);
        QCOMPARE(reloaded.hwAccelMode(), HwAccelMode::Vaapi);
        QCOMPARE(reloaded.videoFilters().brightness, 12);
        QCOMPARE(reloaded.videoFilters().deinterlace, true);
        QCOMPARE(reloaded.videoFilters().aspectRatio, AspectRatio::Ratio16_9);
        QCOMPARE(reloaded.audioEqualizer().enabled, true);
        QCOMPARE(reloaded.audioEqualizer().normalize, true);
        QCOMPARE(reloaded.audioEqualizer().bandGainsDb[0], 4.5);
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
            QVERIFY(store.save());
        }

        ResumeHistoryStore reloaded(json);
        QCOMPARE(reloaded.savedPosition(QStringLiteral("/v/too_early.mp4")), 0.0);
        QCOMPARE(reloaded.savedPosition(QStringLiteral("/v/middle.mkv")), 120.5);
        QCOMPARE(reloaded.savedPosition(QStringLiteral("/v/finished.mkv")), 0.0);
    }

    void testShortcutManager() {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString ini = tmp.filePath(QStringLiteral("sc.ini"));

        ShortcutManager mgr(ini);
        QCOMPARE(mgr.shortcut(QStringLiteral("play_pause")), QKeySequence(Qt::Key_Space));
        mgr.setShortcut(QStringLiteral("play_pause"), QKeySequence(Qt::Key_P));
        QCOMPARE(mgr.shortcut(QStringLiteral("play_pause")), QKeySequence(Qt::Key_P));

        mgr.resetToDefaults();
        QCOMPARE(mgr.shortcut(QStringLiteral("play_pause")), QKeySequence(Qt::Key_Space));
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
    }
};

QTEST_MAIN(TestSettingsResume)
#include "test_settings_resume.moc"
