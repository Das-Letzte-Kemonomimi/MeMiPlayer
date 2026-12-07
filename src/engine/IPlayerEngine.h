#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <QStringView>

#include <array>
#include <cstdint>

namespace memi::engine {

enum class PlaybackState : uint8_t {
    Stopped = 0,
    Loading,
    Playing,
    Paused,
};

enum class HwAccelMode : uint8_t {
    Auto = 0,
    Disabled,
    Vaapi,
    Vdpau,
    D3d11va,
    Dxva2,
    VideoToolbox,
    Nvdec,
};

enum class TrackType : uint8_t {
    Unknown = 0,
    Video,
    Audio,
    Subtitle,
};

enum class AspectRatio : uint8_t {
    Auto = 0,
    Ratio16_9,
    Ratio4_3,
    Ratio21_9,
    Ratio1_1,
};

enum class AudioNormMode : uint8_t {
    Off = 0,
    DynamicNorm,
    LoudnormEbuR128,
};

enum class ReplayGainMode : uint8_t {
    Off = 0,
    Track,
    Album,
};

enum class ToneMappingMode : uint8_t {
    Auto = 0,
    Bt2390,
    Hable,
    Reinhard,
    Clip,
};

enum class EndOfFileStatus : uint8_t {
    Completed = 0,
    Error,
};

struct TrackInfo {
    int id = -1;
    TrackType type = TrackType::Unknown;
    QString title;
    QString lang;
    QString codec;
    bool selected = false;
    bool external = false;
};

struct ChapterInfo {
    int index = 0;
    QString title;
    double timeSeconds = 0.0;
};

struct MediaMetadata {
    QString title;
    QString artist;
    QString album;
    QString videoCodec;
    QString audioCodec;
    QString hwDecCurrent;
    int width = 0;
    int height = 0;
    double fps = 0.0;
    double duration = 0.0;
    bool hasVideo = false;
    bool hasAudio = false;
    bool isSeekable = true;
};

struct VideoFilterSettings {
    int brightness = 0; // -100 .. 100
    int contrast = 0;   // -100 .. 100
    int saturation = 0; // -100 .. 100
    bool deinterlace = false;
    AspectRatio aspectRatio = AspectRatio::Auto;
    int rotationDeg = 0; // 0, 90, 180, 270
    int zoomPercent = 0; // -50 .. 150 (%)
    ToneMappingMode toneMapping = ToneMappingMode::Auto;
};

struct AudioEqualizerSettings {
    bool enabled = false;
    bool normalize = false;
    AudioNormMode normMode = AudioNormMode::Off;
    ReplayGainMode replayGain = ReplayGainMode::Off;
    bool compressorEnabled = false;
    int compressorStrength = 50; // 0 .. 100%
    // 10 ISO bands: 31, 62, 125, 250, 500, 1k, 2k, 4k, 8k, 16k Hz (-12..+12 dB)
    std::array<double, 10> bandGainsDb{0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
};

struct SubtitleSettings {
    int fontSize = 44;
    QString color = QStringLiteral("#FFFFFF");
    QString fontFamily = QStringLiteral("Sans");
    double delaySeconds = 0.0;
    bool visible = true;
};

[[nodiscard]] inline QString aspectRatioToString(AspectRatio ratio) {
    switch (ratio) {
    case AspectRatio::Auto:
        return QStringLiteral("auto");
    case AspectRatio::Ratio16_9:
        return QStringLiteral("16:9");
    case AspectRatio::Ratio4_3:
        return QStringLiteral("4:3");
    case AspectRatio::Ratio21_9:
        return QStringLiteral("21:9");
    case AspectRatio::Ratio1_1:
        return QStringLiteral("1:1");
    }
    return QStringLiteral("auto");
}

[[nodiscard]] inline AspectRatio aspectRatioFromString(QStringView value) {
    if (value == u"16:9") {
        return AspectRatio::Ratio16_9;
    }
    if (value == u"4:3") {
        return AspectRatio::Ratio4_3;
    }
    if (value == u"21:9") {
        return AspectRatio::Ratio21_9;
    }
    if (value == u"1:1") {
        return AspectRatio::Ratio1_1;
    }
    return AspectRatio::Auto;
}

[[nodiscard]] inline TrackType trackTypeFromString(QStringView value) {
    if (value == u"video") {
        return TrackType::Video;
    }
    if (value == u"audio") {
        return TrackType::Audio;
    }
    if (value == u"sub") {
        return TrackType::Subtitle;
    }
    return TrackType::Unknown;
}

/**
 * @brief Abstract playback engine interface decoupling UI from the underlying media backend.
 */
class IPlayerEngine : public QObject {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(IPlayerEngine)

  public:
    explicit IPlayerEngine(QObject* parent = nullptr) : QObject(parent) {}
    ~IPlayerEngine() override = default;

    [[nodiscard]] virtual PlaybackState state() const = 0;
    [[nodiscard]] virtual double position() const = 0;
    [[nodiscard]] virtual double duration() const = 0;
    [[nodiscard]] virtual int volume() const = 0;
    [[nodiscard]] virtual bool isMuted() const = 0;
    [[nodiscard]] virtual double speed() const = 0;
    [[nodiscard]] virtual QString currentSource() const = 0;
    [[nodiscard]] virtual MediaMetadata metadata() const = 0;
    [[nodiscard]] virtual QList<TrackInfo> tracks() const = 0;
    [[nodiscard]] virtual QList<ChapterInfo> chapters() const = 0;

    virtual void load(const QString& source, double startSeconds = 0.0) = 0;
    virtual void play() = 0;
    virtual void pause() = 0;
    virtual void togglePlayPause() = 0;
    virtual void stop() = 0;
    virtual void seekAbsolute(double seconds) = 0;
    virtual void seekRelative(double deltaSeconds) = 0;

    virtual void setVolume(int volumePercent) = 0;
    virtual void setMuted(bool muted) = 0;
    virtual void setSpeed(double rate) = 0;

    virtual void setAudioTrack(int trackId) = 0;
    virtual void setSubtitleTrack(int trackId) = 0;
    virtual void addExternalSubtitle(const QString& filePath) = 0;
    virtual void setChapter(int chapterIndex) = 0;

    virtual void setAudioDelay(double seconds) = 0;
    virtual void applyVideoFilters(const VideoFilterSettings& filters) = 0;
    virtual void applyAudioEqualizer(const AudioEqualizerSettings& eq) = 0;
    virtual void applySubtitleSettings(const SubtitleSettings& subs) = 0;
    virtual void setHwAccelMode(HwAccelMode mode) = 0;
    virtual void setYtDlpMaxHeight(int maxHeight) = 0;
    virtual void setGaplessEnabled(bool enabled) = 0;
    virtual void queueNextGapless(const QString& nextSource) = 0;

    virtual void captureScreenshot(const QString& filePath) = 0;

  signals:
    void stateChanged(memi::engine::PlaybackState newState);
    void positionChanged(double seconds);
    void durationChanged(double seconds);
    void volumeChanged(int volumePercent);
    void mutedChanged(bool muted);
    void speedChanged(double rate);
    void metadataChanged(const memi::engine::MediaMetadata& metadata);
    void tracksChanged(const QList<memi::engine::TrackInfo>& tracks);
    void chaptersChanged(const QList<memi::engine::ChapterInfo>& chapters);
    void mediaLoaded(const QString& source);
    void gaplessTrackAdvanced(const QString& newSource);
    void endOfFileReached(memi::engine::EndOfFileStatus status);
    void errorOccurred(const QString& message);
    void screenshotSaved(const QString& filePath);
};

} // namespace memi::engine
