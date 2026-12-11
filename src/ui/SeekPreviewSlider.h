#pragma once

#include "engine/IPlayerEngine.h"

#include <QFrame>
#include <QImage>
#include <QLabel>
#include <QList>
#include <QSlider>
#include <QString>

#include <memory>
#include <optional>

namespace memi::ui {

/**
 * @brief Interactive seek slider with click-to-seek, chapter markers, and frame preview popup.
 */
class SeekPreviewSlider final : public QSlider {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(SeekPreviewSlider)

  public:
    explicit SeekPreviewSlider(QWidget* parent = nullptr);
    ~SeekPreviewSlider() override = default;

    void setDurationSeconds(double duration);
    void setChapters(const QList<engine::ChapterInfo>& chapters);
    void setLoopPoints(std::optional<double> pointA, std::optional<double> pointB,
                       const QString& summary);
    void showPreviewFrame(int bucketSec, const QImage& image);

  signals:
    void seekRequested(double seconds);
    void hoverTimeChanged(double seconds);

  protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

  private:
    [[nodiscard]] double valueToSeconds(int val) const;
    [[nodiscard]] double xToSeconds(int x) const;
    void updatePopup(int mouseX, double seconds);

    double m_durationSeconds = 0.0;
    QList<engine::ChapterInfo> m_chapters;
    std::optional<double> m_loopPointA;
    std::optional<double> m_loopPointB;
    QString m_loopSummary;
    bool m_dragging = false;

    std::unique_ptr<QFrame> m_popup;
    QLabel* m_thumbLabel = nullptr;
    QLabel* m_timeLabel = nullptr;
    int m_lastHoverBucket = -1;
};

} // namespace memi::ui
