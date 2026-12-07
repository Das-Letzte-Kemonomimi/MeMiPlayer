#pragma once

#include "engine/IPlayerEngine.h"
#include "playlist/PlaylistManager.h"

#include <QObject>
#include <QString>
#include <QVariantMap>

class QWidget;

namespace memi::platform {

/**
 * @brief Snapshot of current player state exported to OS media controls (MPRIS / SMTC / macOS).
 */
struct MediaSessionState {
    engine::PlaybackState playbackState = engine::PlaybackState::Stopped;
    QString title;
    QString artist;
    QString album;
    double positionSeconds = 0.0;
    double durationSeconds = 0.0;
    double rate = 1.0;
    double volume = 1.0; // Normalized 0.0 .. 1.5
    bool shuffle = false;
    playlist::RepeatMode repeatMode = playlist::RepeatMode::Off;
    bool canPlay = false;
    bool canPause = false;
    bool canGoNext = false;
    bool canGoPrevious = false;
    bool canSeek = false;
};

/**
 * @brief Cross-platform OS media session & hardware media key bridge:
 *        Linux MPRIS2 (D-Bus), Windows WM_APPCOMMAND/SMTC, macOS MPNowPlayingInfoCenter.
 */
class MediaSessionBridge final : public QObject {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(MediaSessionBridge)

  public:
    explicit MediaSessionBridge(QObject* parent = nullptr);
    ~MediaSessionBridge() override;

    void start(QWidget* windowForWinId = nullptr);
    void updateState(const MediaSessionState& state);
    void notifySeeked(double positionSeconds);

    [[nodiscard]] bool isActive() const { return m_active; }
    [[nodiscard]] const MediaSessionState& currentState() const { return m_state; }

    [[nodiscard]] static QString mprisPlaybackStatus(engine::PlaybackState state);
    [[nodiscard]] static QString mprisLoopStatus(playlist::RepeatMode mode);
    [[nodiscard]] static playlist::RepeatMode repeatModeFromMpris(const QString& loopStatus);
    [[nodiscard]] static QVariantMap buildMprisMetadata(const MediaSessionState& state);

  signals:
    void playRequested();
    void pauseRequested();
    void playPauseRequested();
    void stopRequested();
    void nextRequested();
    void previousRequested();
    void seekRelativeRequested(double offsetSeconds);
    void seekAbsoluteRequested(double positionSeconds);
    void volumeChangeRequested(double normalizedVolume);
    void loopModeRequested(memi::playlist::RepeatMode mode);
    void shuffleRequested(bool enabled);
    void rateRequested(double rate);
    void raiseRequested();
    void quitRequested();

  private:
    class Backend;
    MediaSessionState m_state;
    bool m_active = false;
    Backend* m_backend = nullptr;
};

} // namespace memi::platform
