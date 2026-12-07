#pragma once

#include "engine/IPlayerEngine.h"
#include "playlist/PlaylistManager.h"
#include "settings/I18nManager.h"
#include "ui/SeekPreviewSlider.h"

#include <QComboBox>
#include <QLabel>
#include <QSlider>
#include <QToolButton>
#include <QWidget>

namespace memi::ui {

/**
 * @brief Bottom transport bar containing seek slider, playback buttons, speed, volume, and view
 * toggles.
 */
class PlayerControlsBar final : public QWidget {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(PlayerControlsBar)

  public:
    explicit PlayerControlsBar(settings::I18nManager* i18n, QWidget* parent = nullptr);

    SeekPreviewSlider* seekSlider() const { return m_seekSlider; }

    void setPlaybackState(engine::PlaybackState state);
    void setPosition(double seconds, double durationSeconds);
    void setVolume(int volume);
    void setMuted(bool muted);
    void setSpeed(double rate);
    void setShuffle(bool enabled);
    void setRepeatMode(playlist::RepeatMode mode);
    void setPlaylistVisible(bool visible);
    void setMiniMode(bool mini);
    void setAlwaysOnTop(bool onTop);
    void retranslate();

  signals:
    void playPauseClicked();
    void stopClicked();
    void prevClicked();
    void nextClicked();
    void seekRequested(double seconds);
    void hoverTimeChanged(double seconds);
    void volumeChanged(int volume);
    void muteToggled();
    void speedSelected(double rate);
    void shuffleToggled();
    void repeatCycled();
    void convertClicked();
    void playlistToggled();
    void miniPlayerToggled();
    void alwaysOnTopToggled();
    void fullscreenToggled();

  private:
    settings::I18nManager* m_i18n = nullptr;

    SeekPreviewSlider* m_seekSlider = nullptr;
    QLabel* m_timeLabel = nullptr;

    QToolButton* m_playPauseBtn = nullptr;
    QToolButton* m_stopBtn = nullptr;
    QToolButton* m_prevBtn = nullptr;
    QToolButton* m_nextBtn = nullptr;
    QToolButton* m_shuffleBtn = nullptr;
    QToolButton* m_repeatBtn = nullptr;

    QComboBox* m_speedCombo = nullptr;
    QToolButton* m_muteBtn = nullptr;
    QSlider* m_volumeSlider = nullptr;
    QLabel* m_volumeLabel = nullptr;

    QToolButton* m_convertBtn = nullptr;
    QToolButton* m_playlistBtn = nullptr;
    QToolButton* m_onTopBtn = nullptr;
    QToolButton* m_miniBtn = nullptr;
    QToolButton* m_fullscreenBtn = nullptr;

    engine::PlaybackState m_state = engine::PlaybackState::Stopped;
    playlist::RepeatMode m_repeatMode = playlist::RepeatMode::Off;
    bool m_muted = false;
    bool m_miniMode = false;
};

} // namespace memi::ui
