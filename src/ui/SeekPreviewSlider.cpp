#include "ui/SeekPreviewSlider.h"

#include "engine/FramePreviewer.h"
#include "playlist/PlaylistModel.h"

#include <QGuiApplication>
#include <QMouseEvent>
#include <QPainter>
#include <QScreen>
#include <QVBoxLayout>

#include <algorithm>

namespace memi::ui {

SeekPreviewSlider::SeekPreviewSlider(QWidget* parent)
    : QSlider(Qt::Horizontal, parent),
      m_popup(std::make_unique<QFrame>(nullptr, Qt::ToolTip | Qt::FramelessWindowHint)) {
    setMouseTracking(true);
    setRange(0, 10000);
    setSingleStep(50);
    setPageStep(250);
    setMinimumHeight(32);

    m_popup->setStyleSheet(
        QStringLiteral("QFrame { background-color: rgba(18, 20, 36, 232); "
                       "border: 1px solid rgba(177, 99, 255, 165); border-radius: 10px; }"
                       "QLabel { color: #f8fafc; background: transparent; border: none; }"));
    auto* lay = new QVBoxLayout(m_popup.get());
    lay->setContentsMargins(6, 6, 6, 6);
    lay->setSpacing(4);

    m_thumbLabel = new QLabel(m_popup.get());
    m_thumbLabel->setAlignment(Qt::AlignCenter);
    m_thumbLabel->setVisible(false);

    m_timeLabel = new QLabel(m_popup.get());
    m_timeLabel->setAlignment(Qt::AlignCenter);
    m_timeLabel->setStyleSheet(QStringLiteral("font-weight: bold; font-size: 11px;"));

    lay->addWidget(m_thumbLabel);
    lay->addWidget(m_timeLabel);
    m_popup->hide();
}

void SeekPreviewSlider::setDurationSeconds(double duration) {
    m_durationSeconds = (std::max)(0.0, duration);
    if (m_durationSeconds <= 0.0) {
        m_popup->hide();
        m_thumbLabel->clear();
        m_thumbLabel->setVisible(false);
    }
    update();
}

void SeekPreviewSlider::setChapters(const QList<engine::ChapterInfo>& chapters) {
    m_chapters = chapters;
    update();
}

void SeekPreviewSlider::setLoopPoints(std::optional<double> pointA, std::optional<double> pointB,
                                      const QString& summary) {
    if (!pointA) {
        pointB.reset();
    }
    m_loopPointA = pointA;
    m_loopPointB = pointB;
    m_loopSummary = pointA ? summary : QString();
    setToolTip(m_loopSummary);
    setAccessibleDescription(m_loopSummary);
    update();
}

void SeekPreviewSlider::showPreviewFrame(int bucketSec, const QImage& image) {
    if (!m_popup->isVisible() || bucketSec != m_lastHoverBucket || image.isNull()) {
        return;
    }
    m_thumbLabel->setPixmap(QPixmap::fromImage(image));
    m_thumbLabel->setVisible(true);
    m_popup->adjustSize();
}

double SeekPreviewSlider::valueToSeconds(int val) const {
    if (m_durationSeconds <= 0.0 || maximum() <= minimum()) {
        return 0.0;
    }
    const double ratio =
        static_cast<double>(val - minimum()) / static_cast<double>(maximum() - minimum());
    return (std::clamp)(ratio * m_durationSeconds, 0.0, m_durationSeconds);
}

double SeekPreviewSlider::xToSeconds(int x) const {
    if (width() <= 0 || m_durationSeconds <= 0.0) {
        return 0.0;
    }
    const double ratio =
        (std::clamp)(static_cast<double>(x) / static_cast<double>(width()), 0.0, 1.0);
    return ratio * m_durationSeconds;
}

void SeekPreviewSlider::updatePopup(int mouseX, double seconds) {
    if (m_durationSeconds <= 0.0) {
        m_popup->hide();
        return;
    }
    const int bucket = engine::FramePreviewer::bucketSeconds(seconds);
    if (bucket != m_lastHoverBucket) {
        m_lastHoverBucket = bucket;
        m_thumbLabel->setVisible(false);
        emit hoverTimeChanged(seconds);
    }

    QString text = playlist::PlaylistModel::formatDuration(seconds);
    if (text.isEmpty()) {
        text = QStringLiteral("00:00");
    }
    for (int i = static_cast<int>(m_chapters.size()) - 1; i >= 0; --i) {
        if (seconds >= m_chapters[i].timeSeconds) {
            text += QStringLiteral("\n%1").arg(m_chapters[i].title);
            break;
        }
    }
    m_timeLabel->setText(text);
    m_popup->adjustSize();

    const QPoint globalPos = mapToGlobal(QPoint(mouseX, 0));
    int px = globalPos.x() - m_popup->width() / 2;
    int py = globalPos.y() - m_popup->height() - 10;

    if (const QScreen* scr = QGuiApplication::screenAt(globalPos)) {
        const QRect avail = scr->availableGeometry();
        px = (std::clamp)(px, avail.left() + 4,
                          (std::max)(avail.left() + 4, avail.right() - m_popup->width() - 4));
        py = (std::max)(avail.top() + 4, py);
    }
    m_popup->move(px, py);
    m_popup->show();
}

void SeekPreviewSlider::paintEvent(QPaintEvent* event) {
    QSlider::paintEvent(event);

    if (m_durationSeconds <= 0.0) {
        return;
    }

    QPainter p(this);
    p.setPen(Qt::NoPen);
    if (!m_loopSummary.isEmpty()) {
        QFont labelFont = p.font();
        labelFont.setPointSize(8);
        labelFont.setBold(true);
        p.setFont(labelFont);
        p.setPen(palette().color(QPalette::Text));
        p.drawText(QRect(0, 0, width() - 4, 11), Qt::AlignRight | Qt::AlignVCenter, m_loopSummary);
        p.setPen(Qt::NoPen);
    }

    const auto xForTime = [this](double seconds) {
        const double ratio = std::clamp(seconds / m_durationSeconds, 0.0, 1.0);
        return static_cast<int>(ratio * static_cast<double>(width()));
    };
    const int markerY = height() / 2;
    const QColor markerColor = palette().color(QPalette::Highlight);
    if (m_loopPointA && m_loopPointB && *m_loopPointB > *m_loopPointA) {
        QColor loopColor = markerColor;
        loopColor.setAlpha(72);
        p.setBrush(loopColor);
        p.drawRoundedRect(QRect(xForTime(*m_loopPointA), markerY - 2,
                                xForTime(*m_loopPointB) - xForTime(*m_loopPointA), 4),
                          2, 2);
    }

    const auto drawLoopMarker = [&p, markerY, markerColor, this](int x, int labelCenter,
                                                                 const QString& label) {
        p.setPen(QPen(markerColor, 2));
        p.drawLine(x, markerY - 5, x, markerY + 5);
        QFont labelFont = p.font();
        labelFont.setPointSize(8);
        labelFont.setBold(true);
        p.setFont(labelFont);
        p.setPen(markerColor);
        const int labelX = std::clamp(labelCenter - 5, 0, (std::max)(0, width() - 10));
        p.drawText(QRect(labelX, height() - 10, 10, 10), Qt::AlignCenter, label);
    };
    if (m_loopPointA && m_loopPointB) {
        const int pointAX = xForTime(*m_loopPointA);
        const int pointBX = xForTime(*m_loopPointB);
        const bool pointsAreClose = std::abs(pointBX - pointAX) < 14;
        drawLoopMarker(pointAX, pointAX - (pointsAreClose ? 6 : 0), QStringLiteral("A"));
        drawLoopMarker(pointBX, pointBX + (pointsAreClose ? 6 : 0), QStringLiteral("B"));
    } else if (m_loopPointA) {
        const int pointAX = xForTime(*m_loopPointA);
        drawLoopMarker(pointAX, pointAX, QStringLiteral("A"));
    }

    if (!m_chapters.isEmpty()) {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(250, 204, 21, 190));
        for (const auto& ch : m_chapters) {
            if (ch.timeSeconds <= 0.0 || ch.timeSeconds >= m_durationSeconds) {
                continue;
            }
            const int x = static_cast<int>((ch.timeSeconds / m_durationSeconds) * width());
            p.drawRect(x - 1, markerY - 5, 2, 10);
        }
    }
}

void SeekPreviewSlider::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && m_durationSeconds > 0.0) {
        m_dragging = true;
        const double ratio =
            (std::clamp)(static_cast<double>(event->pos().x()) / (std::max)(1, width()), 0.0, 1.0);
        const int newVal =
            minimum() + static_cast<int>(ratio * static_cast<double>(maximum() - minimum()));
        setValue(newVal);
        emit seekRequested(valueToSeconds(newVal));
        event->accept();
        return;
    }
    QSlider::mousePressEvent(event);
}

void SeekPreviewSlider::mouseMoveEvent(QMouseEvent* event) {
    const double sec = xToSeconds(event->pos().x());
    updatePopup(event->pos().x(), sec);

    if (m_dragging && m_durationSeconds > 0.0) {
        const double ratio =
            (std::clamp)(static_cast<double>(event->pos().x()) / (std::max)(1, width()), 0.0, 1.0);
        const int newVal =
            minimum() + static_cast<int>(ratio * static_cast<double>(maximum() - minimum()));
        setValue(newVal);
        emit seekRequested(valueToSeconds(newVal));
        event->accept();
        return;
    }
    QSlider::mouseMoveEvent(event);
}

void SeekPreviewSlider::mouseReleaseEvent(QMouseEvent* event) {
    if (m_dragging && event->button() == Qt::LeftButton) {
        m_dragging = false;
        emit seekRequested(valueToSeconds(value()));
        event->accept();
        return;
    }
    QSlider::mouseReleaseEvent(event);
}

void SeekPreviewSlider::leaveEvent(QEvent* event) {
    m_popup->hide();
    m_lastHoverBucket = -1;
    QSlider::leaveEvent(event);
}

} // namespace memi::ui
