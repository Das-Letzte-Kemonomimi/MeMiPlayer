#pragma once

#include "engine/AudioSpectrumExtractor.h"

#include <QTimer>
#include <QWidget>
#include <array>

namespace memi::ui {

/**
 * @brief Real-time FFT spectrum & mirrored waveform visualizer for audio playback.
 */
class AudioVisualizerWidget final : public QWidget {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(AudioVisualizerWidget)

  public:
    explicit AudioVisualizerWidget(engine::AudioSpectrumExtractor* extractor,
                                   QWidget* parent = nullptr);

    void setPlaybackInfo(const QString& title, const QString& subtitle, double positionSeconds,
                         bool isPlaying);
    void setPositionSeconds(double seconds);
    void setPlaying(bool playing);

  protected:
    void paintEvent(QPaintEvent* event) override;

  private slots:
    void onTick();

  private:
    engine::AudioSpectrumExtractor* m_extractor = nullptr;
    QTimer m_timer;
    std::array<float, engine::AudioSpectrumExtractor::kBandCount> m_displayBands{};
    QString m_title;
    QString m_subtitle;
    double m_positionSeconds = 0.0;
    double m_phase = 0.0;
    bool m_playing = false;
};

} // namespace memi::ui
