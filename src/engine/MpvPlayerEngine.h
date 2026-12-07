#pragma once

#include "engine/IPlayerEngine.h"

#include <mpv/client.h>
#include <mpv/render_gl.h>

#include <QMutex>

namespace memi::engine {

struct CodecEntry {
    QString codec;
    QString description;
};

/**
 * @brief libmpv-backed implementation of IPlayerEngine with OpenGL render context support.
 */
class MpvPlayerEngine final : public IPlayerEngine {
    Q_OBJECT

  public:
    explicit MpvPlayerEngine(QObject* parent = nullptr);
    ~MpvPlayerEngine() override;

    bool isInitialized() const { return m_mpv != nullptr; }

    QList<CodecEntry> supportedDecoders() const;
    QList<QString> supportedDemuxers() const;

    // OpenGL render context lifecycle (called from VideoWidget on the GL thread)
    bool initRenderContext(void* (*getProcAddress)(void*, const char*), void* procAddressCtx);
    void renderFrame(int fbo, int width, int height, bool flipY = true);
    void reportSwap();
    void destroyRenderContext();

    PlaybackState state() const override { return m_state; }
    double position() const override { return m_position; }
    double duration() const override { return m_duration; }
    int volume() const override { return m_volume; }
    bool isMuted() const override { return m_muted; }
    double speed() const override { return m_speed; }
    QString currentSource() const override { return m_currentSource; }
    MediaMetadata metadata() const override { return m_metadata; }
    QList<TrackInfo> tracks() const override { return m_tracks; }
    QList<ChapterInfo> chapters() const override { return m_chapters; }

    void load(const QString& source, double startSeconds = 0.0) override;
    void play() override;
    void pause() override;
    void togglePlayPause() override;
    void stop() override;
    void seekAbsolute(double seconds) override;
    void seekRelative(double deltaSeconds) override;

    void setVolume(int volumePercent) override;
    void setMuted(bool muted) override;
    void setSpeed(double rate) override;

    void setAudioTrack(int trackId) override;
    void setSubtitleTrack(int trackId) override;
    void addExternalSubtitle(const QString& filePath) override;
    void setChapter(int chapterIndex) override;

    void setAudioDelay(double seconds) override;
    void applyVideoFilters(const VideoFilterSettings& filters) override;
    void applyAudioEqualizer(const AudioEqualizerSettings& eq) override;
    void applySubtitleSettings(const SubtitleSettings& subs) override;
    void setHwAccelMode(HwAccelMode mode) override;
    void setYtDlpMaxHeight(int maxHeight) override;

    void captureScreenshot(const QString& filePath) override;

    static QString hwAccelToMpvString(HwAccelMode mode);
    static QString buildEqualizerFilterString(const AudioEqualizerSettings& eq);

  signals:
    void frameReadyToDraw();

  private slots:
    void processMpvEvents();

  private:
    static void onMpvWakeup(void* ctx);
    static void onRenderUpdate(void* ctx);

    void handlePropertyChange(mpv_event_property* prop);
    void refreshTracks();
    void refreshChapters();
    void refreshMetadata();
    void setState(PlaybackState newState);
    void setOptionString(const char* name, const QString& value);
    void setPropertyString(const char* name, const QString& value);
    void setPropertyDouble(const char* name, double value);
    void setPropertyFlag(const char* name, bool value);

    mpv_handle* m_mpv = nullptr;
    mpv_render_context* m_renderCtx = nullptr;
    QMutex m_renderMutex;

    PlaybackState m_state = PlaybackState::Stopped;
    double m_position = 0.0;
    double m_duration = 0.0;
    int m_volume = 100;
    bool m_muted = false;
    double m_speed = 1.0;
    bool m_pausedForFile = false;
    bool m_eofReached = false;
    double m_pendingStartSeconds = 0.0;

    QString m_currentSource;
    QString m_pendingScreenshotPath;
    MediaMetadata m_metadata;
    QList<TrackInfo> m_tracks;
    QList<ChapterInfo> m_chapters;
};

} // namespace memi::engine
