#include "ui/AudioVisualizerWidget.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QSvgRenderer>

#include <algorithm>
#include <chrono>
#include <cmath>

namespace memi::ui {

using namespace std::chrono_literals;

AudioVisualizerWidget::AudioVisualizerWidget(engine::AudioSpectrumExtractor* extractor,
                                             QWidget* parent)
    : QWidget(parent), m_extractor(extractor) {
    setMinimumSize(320, 180);
    m_timer.setInterval(24ms); // ~42 FPS smooth animation
    connect(&m_timer, &QTimer::timeout, this, &AudioVisualizerWidget::onTick);
    m_timer.start();
}

void AudioVisualizerWidget::setPlaybackInfo(const QString& title, const QString& subtitle,
                                            double positionSeconds, bool isPlaying) {
    m_title = title;
    m_subtitle = subtitle;
    m_positionSeconds = positionSeconds;
    m_playing = isPlaying;
    update();
}

void AudioVisualizerWidget::setPositionSeconds(double seconds) {
    m_positionSeconds = seconds;
}

void AudioVisualizerWidget::setPlaying(bool playing) {
    m_playing = playing;
}

void AudioVisualizerWidget::onTick() {
    if (!isVisible()) {
        return;
    }

    std::array<float, engine::AudioSpectrumExtractor::kBandCount> target{};
    if (m_playing) {
        m_phase += 0.12;
        if (m_extractor && m_extractor->hasSpectrum()) {
            target = m_extractor->bandsAtTime(m_positionSeconds);
        } else {
            // Smooth fallback reactive bars for live audio streams without pre-extracted PCM
            for (size_t i = 0; i < target.size(); ++i) {
                const double f = static_cast<double>(i) * 0.35;
                const double val =
                    0.35 + 0.28 * std::sin(m_phase + f) + 0.22 * std::cos(m_phase * 1.7 - f * 0.6);
                target[i] = static_cast<float>(std::clamp(val, 0.05, 0.92));
            }
        }
    }

    bool changed = false;
    for (size_t i = 0; i < m_displayBands.size(); ++i) {
        const float next = (target[i] > m_displayBands[i])
                               ? (m_displayBands[i] * 0.45f + target[i] * 0.55f)
                               : (m_displayBands[i] * 0.84f + target[i] * 0.16f);
        if (std::abs(next - m_displayBands[i]) > 0.002f) {
            m_displayBands[i] = next;
            changed = true;
        }
    }

    if (changed || m_playing) {
        update();
    }
}

void AudioVisualizerWidget::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF r = rect();
    QLinearGradient bg(r.topLeft(), r.bottomRight());
    bg.setColorAt(0.0, QColor(12, 15, 24));
    bg.setColorAt(0.5, QColor(18, 22, 36));
    bg.setColorAt(1.0, QColor(10, 13, 20));
    p.fillRect(r, bg);

    // Subtle ambient glow behind spectrum
    QRadialGradient glow(r.center(), std::max(r.width(), r.height()) * 0.45);
    glow.setColorAt(0.0, QColor(124, 92, 255, 48));
    glow.setColorAt(0.6, QColor(56, 189, 248, 20));
    glow.setColorAt(1.0, Qt::transparent);
    p.fillRect(r, glow);

    // Track header
    if (!m_title.isEmpty()) {
        p.setPen(QColor(236, 242, 252));
        QFont titleFont = font();
        titleFont.setPointSize(16);
        titleFont.setBold(true);
        p.setFont(titleFont);
        p.drawText(QRectF(24, 24, r.width() - 48, 34), Qt::AlignCenter, m_title);

        if (!m_subtitle.isEmpty()) {
            p.setPen(QColor(148, 163, 184));
            QFont subFont = font();
            subFont.setPointSize(11);
            p.setFont(subFont);
            p.drawText(QRectF(24, 60, r.width() - 48, 24), Qt::AlignCenter, m_subtitle);
        }
    } else {
        QSvgRenderer svg(QStringLiteral(":/icons/memiplayer.svg"));
        const qreal iconSize = std::min(r.width(), r.height()) * 0.25;
        QRectF iconRect((r.width() - iconSize) * 0.5, (r.height() - iconSize) * 0.42, iconSize,
                        iconSize);
        svg.render(&p, iconRect);
    }

    // Spectrum bars
    const int n = static_cast<int>(m_displayBands.size());
    const qreal marginX = std::max<qreal>(28.0, r.width() * 0.08);
    const qreal areaW = std::max<qreal>(40.0, r.width() - 2.0 * marginX);
    const qreal baseY = r.height() * 0.78;
    const qreal maxBarH = r.height() * 0.42;
    const qreal step = areaW / static_cast<qreal>(n);
    const qreal barW = std::max<qreal>(3.0, step * 0.62);

    QLinearGradient barGrad(0, baseY - maxBarH, 0, baseY);
    barGrad.setColorAt(0.0, QColor(52, 211, 153));
    barGrad.setColorAt(0.45, QColor(56, 189, 248));
    barGrad.setColorAt(1.0, QColor(124, 92, 255));

    for (int i = 0; i < n; ++i) {
        const qreal amp = std::clamp<qreal>(m_displayBands[static_cast<size_t>(i)], 0.02, 1.0);
        const qreal barH = amp * maxBarH;
        const qreal x = marginX + i * step + (step - barW) * 0.5;

        QRectF barRect(x, baseY - barH, barW, barH);
        p.setPen(Qt::NoPen);
        p.setBrush(barGrad);
        p.drawRoundedRect(barRect, barW * 0.35, barW * 0.35);

        // Soft reflection
        QRectF reflRect(x, baseY + 4.0, barW, barH * 0.22);
        p.setBrush(QColor(124, 92, 255, 55));
        p.drawRoundedRect(reflRect, barW * 0.35, barW * 0.35);
    }
}

} // namespace memi::ui
