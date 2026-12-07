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
    bg.setColorAt(0.0, QColor(9, 10, 18));
    bg.setColorAt(0.5, QColor(15, 18, 36));
    bg.setColorAt(1.0, QColor(9, 11, 21));
    p.fillRect(r, bg);

    // Auralune-style layered ambient glass glow blobs
    QRadialGradient leftOrb(QPointF(r.width() * 0.25, r.height() * 0.35),
                            (std::max)(r.width(), r.height()) * 0.45);
    leftOrb.setColorAt(0.0, QColor(177, 99, 255, 62));
    leftOrb.setColorAt(0.6, QColor(249, 68, 98, 24));
    leftOrb.setColorAt(1.0, Qt::transparent);
    p.fillRect(r, leftOrb);

    QRadialGradient rightOrb(QPointF(r.width() * 0.78, r.height() * 0.62),
                             (std::max)(r.width(), r.height()) * 0.42);
    rightOrb.setColorAt(0.0, QColor(6, 182, 212, 52));
    rightOrb.setColorAt(0.6, QColor(16, 185, 129, 20));
    rightOrb.setColorAt(1.0, Qt::transparent);
    p.fillRect(r, rightOrb);

    // Frosted glassmorphic track header card
    if (!m_title.isEmpty()) {
        const qreal cardW = (std::min)(r.width() - 48.0, 560.0);
        const qreal cardH = m_subtitle.isEmpty() ? 52.0 : 76.0;
        const QRectF glassCard((r.width() - cardW) * 0.5, 22.0, cardW, cardH);

        p.setBrush(QColor(25, 28, 48, 155));
        p.setPen(QPen(QColor(255, 255, 255, 32), 1.0));
        p.drawRoundedRect(glassCard, 14.0, 14.0);

        p.setPen(QColor(248, 250, 252));
        QFont titleFont = font();
        titleFont.setPointSize(15);
        titleFont.setBold(true);
        p.setFont(titleFont);
        p.drawText(QRectF(glassCard.left() + 16, glassCard.top() + 10, cardW - 32, 30),
                   Qt::AlignCenter, m_title);

        if (!m_subtitle.isEmpty()) {
            p.setPen(QColor(148, 163, 184));
            QFont subFont = font();
            subFont.setPointSize(11);
            p.setFont(subFont);
            p.drawText(QRectF(glassCard.left() + 16, glassCard.top() + 42, cardW - 32, 22),
                       Qt::AlignCenter, m_subtitle);
        }
    } else {
        QSvgRenderer svg(QStringLiteral(":/icons/memiplayer.svg"));
        const qreal iconSize = (std::min)(r.width(), r.height()) * 0.25;
        const QRectF iconRect((r.width() - iconSize) * 0.5, (r.height() - iconSize) * 0.42,
                              iconSize, iconSize);
        svg.render(&p, iconRect);
    }

    // Spectrum bars
    const int n = static_cast<int>(m_displayBands.size());
    const qreal marginX = (std::max)(qreal{28.0}, r.width() * 0.08);
    const qreal areaW = (std::max)(qreal{40.0}, r.width() - 2.0 * marginX);
    const qreal baseY = r.height() * 0.80;
    const qreal maxBarH = r.height() * 0.40;
    const qreal step = areaW / static_cast<qreal>(n);
    const qreal barW = (std::max)(qreal{3.0}, step * 0.62);

    QLinearGradient barGrad(0, baseY - maxBarH, 0, baseY);
    barGrad.setColorAt(0.0, QColor(16, 185, 129));
    barGrad.setColorAt(0.45, QColor(6, 182, 212));
    barGrad.setColorAt(1.0, QColor(177, 99, 255));

    for (int i = 0; i < n; ++i) {
        const qreal val = static_cast<qreal>(m_displayBands[static_cast<size_t>(i)]);
        const qreal amp = (std::clamp)(val, qreal{0.02}, qreal{1.0});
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
