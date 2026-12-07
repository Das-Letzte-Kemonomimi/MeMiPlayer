#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <array>

namespace memi::engine {

enum class PlaybackState { Stopped, Loading, Playing, Paused };

enum class HwAccelMode { Auto, Disabled, Vaapi, Vdpau, D3d11va, Dxva2, VideoToolbox, Nvdec };

struct TrackInfo {
    int id = -1;
    QString type; // "video", "audio", "sub"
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
    QString aspectRatio = QStringLiteral("auto"); // "auto", "16:9", "4:3", "21:9", "1:1"
};

struct AudioEqualizerSettings {
    bool enabled = false;
    bool normalize = false;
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

/**
 * @brief Abstract playback engine interface decoupling UI from the underlying media backend.
 */
class IPlayerEngine : public QObject {
    Q_OBJECT

  public:
    explicit IPlayerEngine(QObject* parent = nullptr) : QObject(parent) {}
    ~IPlayerEngine() override = default;

    virtual PlaybackState state() const = 0;
    virtual double position() const = 0;
    virtual double duration() const = 0;
    virtual int volume() const = 0;
    virtual bool isMuted() const = 0;
    virtual double speed() const = 0;
    virtual QString currentSource() const = 0;
    virtual MediaMetadata metadata() const = 0;
    virtual QList<TrackInfo> tracks() const = 0;
    virtual QList<ChapterInfo> chapters() const = 0;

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
    void endOfFileReached(bool byError);
    void errorOccurred(const QString& message);
    void screenshotSaved(const QString& filePath);
};

} // namespace memi::engine
