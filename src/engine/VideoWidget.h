#pragma once

#include <QOpenGLWidget>
#include <QPoint>

namespace memi::engine {

class MpvPlayerEngine;

/**
 * @brief OpenGL video output surface bound to MpvPlayerEngine's render context.
 */
class VideoWidget final : public QOpenGLWidget {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(VideoWidget)

  public:
    explicit VideoWidget(MpvPlayerEngine* engine, QWidget* parent = nullptr);
    ~VideoWidget() override;

    void setDragMoveEnabled(bool enabled) { m_dragMoveEnabled = enabled; }

  signals:
    void doubleClicked();
    void middleClicked();
    void wheelScrolled(int deltaY, int deltaX, Qt::KeyboardModifiers modifiers);
    void dragMoveRequested(const QPoint& globalDelta);
    void contextMenuRequested(const QPoint& globalPos);
    void filesDropped(const QStringList& paths);

  protected:
    void initializeGL() override;
    void paintGL() override;
    void resizeGL(int w, int h) override;

    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

  private:
    static void* getProcAddress(void* ctx, const char* name);

    MpvPlayerEngine* m_engine = nullptr;
    bool m_dragMoveEnabled = false;
    bool m_dragging = false;
    QPoint m_lastGlobalPos;
};

} // namespace memi::engine
