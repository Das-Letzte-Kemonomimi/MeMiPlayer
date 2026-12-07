#pragma once

#include <QOpenGLWidget>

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

  signals:
    void doubleClicked();
    void contextMenuRequested(const QPoint& globalPos);
    void filesDropped(const QStringList& paths);

  protected:
    void initializeGL() override;
    void paintGL() override;
    void resizeGL(int w, int h) override;

    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

  private:
    static void* getProcAddress(void* ctx, const char* name);

    MpvPlayerEngine* m_engine = nullptr;
};

} // namespace memi::engine
