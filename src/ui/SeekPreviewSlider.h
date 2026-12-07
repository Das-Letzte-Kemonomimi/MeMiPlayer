#pragma once

#include "engine/IPlayerEngine.h"

#include <QFrame>
#include <QImage>
#include <QLabel>
#include <QList>
#include <QSlider>

namespace memi::ui {

/**
 * @brief Interactive seek slider with click-to-seek, chapter markers, and frame preview popup.
 */
class SeekPreviewSlider final : public QSlider {
    Q_OBJECT

  public:
    explicit SeekPreviewSlider(QWidget* parent = nullptr);
    ~SeekPreviewSlider() override;

    void setDurationSeconds(double duration);
    void setChapters(const QList<engine::ChapterInfo>& chapters);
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
    double valueToSeconds(int val) const;
    double xToSeconds(int x) const;
    void updatePopup(int mouseX, double seconds);

    double m_durationSeconds = 0.0;
    QList<engine::ChapterInfo> m_chapters;
    bool m_dragging = false;

    QFrame* m_popup = nullptr;
    QLabel* m_thumbLabel = nullptr;
    QLabel* m_timeLabel = nullptr;
    int m_lastHoverBucket = -1;
};

} // namespace memi::ui
