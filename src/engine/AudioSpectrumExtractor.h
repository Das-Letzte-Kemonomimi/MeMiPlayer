#pragma once

#include <QObject>
#include <QPointer>
#include <QProcess>
#include <QString>

#include <array>
#include <span>
#include <vector>

namespace memi::engine {

/**
 * @brief Pre-extracts lightweight mono PCM frames via ffmpeg and computes 32-band FFT spectrums
 *        synchronized with playback position for real-time audio visualizations.
 */
class AudioSpectrumExtractor final : public QObject {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(AudioSpectrumExtractor)

  public:
    static constexpr int kBandCount = 32;
    static constexpr int kSampleRate = 11025;
    static constexpr int kFftSize = 512;
    static constexpr int kHopSamples = 256; // ~43 FPS resolution

    explicit AudioSpectrumExtractor(QObject* parent = nullptr);
    ~AudioSpectrumExtractor() override;

    void loadSource(const QString& source);
    void clear();
    [[nodiscard]] bool hasSpectrum() const noexcept { return !m_frames.empty(); }

    [[nodiscard]] std::array<float, kBandCount> bandsAtTime(double seconds) const;

    [[nodiscard]] static std::array<float, kBandCount>
    computeFftBands(std::span<const float> samples);

  signals:
    void spectrumReady();

  private:
    std::vector<std::array<float, kBandCount>> m_frames;
    QPointer<QProcess> m_process;
    QByteArray m_pcmBuffer;
    QString m_source;
};

} // namespace memi::engine
