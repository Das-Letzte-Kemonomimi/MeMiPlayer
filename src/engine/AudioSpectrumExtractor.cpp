#include "engine/AudioSpectrumExtractor.h"

#include <QFileInfo>
#include <QStandardPaths>
#include <QUrl>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <cstring>

namespace memi::engine {

namespace {

constexpr double kPi = 3.14159265358979323846;

void fftInPlace(std::vector<std::complex<float>>& data) {
    const size_t n = data.size();
    for (size_t i = 1, j = 0; i < n; ++i) {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) {
            j ^= bit;
        }
        j ^= bit;
        if (i < j) {
            std::swap(data[i], data[j]);
        }
    }

    for (size_t len = 2; len <= n; len <<= 1) {
        const float angle = static_cast<float>(-2.0 * kPi / static_cast<double>(len));
        const std::complex<float> wlen(std::cos(angle), std::sin(angle));
        for (size_t i = 0; i < n; i += len) {
            std::complex<float> w(1.0f, 0.0f);
            for (size_t j = 0; j < len / 2; ++j) {
                const std::complex<float> u = data[i + j];
                const std::complex<float> v = data[i + j + len / 2] * w;
                data[i + j] = u + v;
                data[i + j + len / 2] = u - v;
                w *= wlen;
            }
        }
    }
}

} // namespace

AudioSpectrumExtractor::AudioSpectrumExtractor(QObject* parent) : QObject(parent) {}

AudioSpectrumExtractor::~AudioSpectrumExtractor() {
    clear();
}

void AudioSpectrumExtractor::clear() {
    if (m_process) {
        m_process->kill();
        m_process->waitForFinished(300);
        m_process->deleteLater();
        m_process = nullptr;
    }
    m_pcmBuffer.clear();
    m_frames.clear();
    m_source.clear();
}

void AudioSpectrumExtractor::loadSource(const QString& source) {
    clear();
    m_source = source;

    if (source.isEmpty() || QStandardPaths::findExecutable(QStringLiteral("ffmpeg")).isEmpty()) {
        return;
    }

    const QUrl url = QUrl::fromUserInput(source);
    const QString localPath = url.isLocalFile() ? url.toLocalFile() : source;
    if (!QFileInfo::exists(localPath)) {
        return;
    }

    auto* proc = new QProcess(this);
    m_process = proc;

    const QStringList args = {
        QStringLiteral("-nostdin"),   QStringLiteral("-hide_banner"),
        QStringLiteral("-loglevel"),  QStringLiteral("error"),
        QStringLiteral("-t"),         QStringLiteral("720"),
        QStringLiteral("-i"),         localPath,
        QStringLiteral("-vn"),        QStringLiteral("-ac"),
        QStringLiteral("1"),          QStringLiteral("-ar"),
        QString::number(kSampleRate), QStringLiteral("-f"),
        QStringLiteral("s16le"),      QStringLiteral("pipe:1"),
    };

    connect(proc, &QProcess::readyReadStandardOutput, this, [this, proc]() {
        m_pcmBuffer.append(proc->readAllStandardOutput());
        constexpr int frameBytes = kHopSamples * static_cast<int>(sizeof(int16_t));
        constexpr int windowBytes = kFftSize * static_cast<int>(sizeof(int16_t));

        while (m_pcmBuffer.size() >= windowBytes) {
            std::array<int16_t, kFftSize> raw{};
            std::memcpy(raw.data(), m_pcmBuffer.constData(), static_cast<size_t>(windowBytes));
            std::array<float, kFftSize> samples{};
            for (size_t i = 0; i < static_cast<size_t>(kFftSize); ++i) {
                samples[i] = static_cast<float>(raw[i]) / 32768.0f;
            }
            m_frames.push_back(computeFftBands(samples));
            m_pcmBuffer.remove(0, frameBytes);
        }
    });

    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this, proc](int, QProcess::ExitStatus) {
                m_pcmBuffer.clear();
                proc->deleteLater();
                m_process = nullptr;
                emit spectrumReady();
            });

    proc->start(QStringLiteral("ffmpeg"), args);
}

std::array<float, AudioSpectrumExtractor::kBandCount>
AudioSpectrumExtractor::computeFftBands(std::span<const float> samples) {
    std::array<float, kBandCount> bands{};
    if (samples.empty()) {
        return bands;
    }

    std::vector<std::complex<float>> fft(kFftSize, std::complex<float>(0.0f, 0.0f));
    const size_t n = (std::min)(samples.size(), static_cast<size_t>(kFftSize));
    for (size_t i = 0; i < n; ++i) {
        const float w =
            0.5f * (1.0f - std::cos(static_cast<float>(2.0 * kPi * static_cast<double>(i) /
                                                       static_cast<double>(kFftSize - 1))));
        fft[i] = std::complex<float>(samples[i] * w, 0.0f);
    }

    fftInPlace(fft);

    constexpr int halfBins = kFftSize / 2;
    for (int b = 0; b < kBandCount; ++b) {
        const float t0 = static_cast<float>(b) / static_cast<float>(kBandCount);
        const float t1 = static_cast<float>(b + 1) / static_cast<float>(kBandCount);
        const int binStart =
            (std::clamp)(static_cast<int>(std::pow(static_cast<float>(halfBins), t0)), 1,
                         halfBins - 1);
        const int binEnd =
            (std::clamp)((std::max)(binStart + 1,
                                    static_cast<int>(std::pow(static_cast<float>(halfBins), t1))),
                         binStart + 1, halfBins);

        float sum = 0.0f;
        for (int k = binStart; k < binEnd; ++k) {
            sum += std::abs(fft[static_cast<size_t>(k)]);
        }
        const float avg = sum / static_cast<float>(binEnd - binStart);
        bands[static_cast<size_t>(b)] =
            (std::clamp)(std::log10(1.0f + avg * 2.5f) / 1.5f, 0.0f, 1.0f);
    }

    return bands;
}

std::array<float, AudioSpectrumExtractor::kBandCount>
AudioSpectrumExtractor::bandsAtTime(double seconds) const {
    std::array<float, kBandCount> out{};
    if (m_frames.empty() || seconds < 0.0) {
        return out;
    }

    constexpr double framesPerSec =
        static_cast<double>(kSampleRate) / static_cast<double>(kHopSamples);
    const size_t idx = static_cast<size_t>(seconds * framesPerSec);
    if (idx >= m_frames.size()) {
        return out;
    }
    return m_frames[idx];
}

} // namespace memi::engine
