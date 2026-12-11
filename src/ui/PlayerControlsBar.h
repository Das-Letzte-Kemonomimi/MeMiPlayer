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

#include <optional>

class QMenu;

namespace memi::ui {

/**
 * @brief Auralune-style bottom player deck with media/DSP status chips, seek bar, and transport
 * controls.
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
    void setPipMode(bool pip);
    void setAlwaysOnTop(bool onTop);
    void setAbLoopState(std::optional<double> pointA, std::optional<double> pointB);
    void setMediaAvailable(bool available);
    void setBookmarksMenu(QMenu* menu);
    void setMediaInfo(const QString& title, const QString& detailTag = {});
    void setDspStatus(bool eqActive, bool compActive, bool normActive, const QString& hwLabel);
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
    void equalizerClicked();
    void videoEffectsClicked();
    void loopPointAClicked();
    void loopPointBClicked();
    void loopClearClicked();
    void bookmarkClicked();
    void exportClipClicked();
    void convertClicked();
    void playlistToggled();
    void miniPlayerToggled();
    void pipToggled();
    void alwaysOnTopToggled();
    void fullscreenToggled();
    void subtitleClicked();
    void screenshotClicked();

  private:
    settings::I18nManager* m_i18n = nullptr;

    QWidget* m_infoRowWidget = nullptr;
    QLabel* m_mediaTitleLabel = nullptr;
    QLabel* m_statePill = nullptr;
    QLabel* m_hwPill = nullptr;
    QLabel* m_dspPill = nullptr;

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

    QToolButton* m_eqBtn = nullptr;
    QToolButton* m_fxBtn = nullptr;
    QToolButton* m_loopABtn = nullptr;
    QToolButton* m_loopBBtn = nullptr;
    QToolButton* m_loopClearBtn = nullptr;
    QToolButton* m_bookmarkBtn = nullptr;
    QToolButton* m_clipBtn = nullptr;
    QToolButton* m_convertBtn = nullptr;
    QToolButton* m_playlistBtn = nullptr;
    QToolButton* m_onTopBtn = nullptr;
    QToolButton* m_miniBtn = nullptr;
    QToolButton* m_pipBtn = nullptr;
    QToolButton* m_fullscreenBtn = nullptr;
    QToolButton* m_subtitleBtn = nullptr;
    QToolButton* m_screenshotBtn = nullptr;

    engine::PlaybackState m_state = engine::PlaybackState::Stopped;
    playlist::RepeatMode m_repeatMode = playlist::RepeatMode::Off;
    std::optional<double> m_loopPointA;
    std::optional<double> m_loopPointB;
    QString m_mediaTitle;
    bool m_mediaAvailable = false;
    bool m_muted = false;
    bool m_miniMode = false;
};

} // namespace memi::ui
