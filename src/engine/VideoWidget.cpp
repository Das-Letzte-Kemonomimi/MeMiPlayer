#include "engine/VideoWidget.h"

#include "engine/MpvPlayerEngine.h"

#include <QContextMenuEvent>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QMouseEvent>
#include <QOpenGLContext>
#include <QOpenGLFunctions>
#include <QUrl>

namespace memi::engine {

VideoWidget::VideoWidget(MpvPlayerEngine* engine, QWidget* parent)
    : QOpenGLWidget(parent), m_engine(engine) {
    setAcceptDrops(true);
    setMouseTracking(true);
    setMinimumSize(320, 180);

    if (m_engine) {
        connect(m_engine, &MpvPlayerEngine::frameReadyToDraw, this,
                QOverload<>::of(&VideoWidget::update));
    }
}

VideoWidget::~VideoWidget() {
    if (m_engine && context()) {
        makeCurrent();
        m_engine->destroyRenderContext();
        doneCurrent();
    }
}

void* VideoWidget::getProcAddress(void* ctx, const char* name) {
    Q_UNUSED(ctx);
    QOpenGLContext* glCtx = QOpenGLContext::currentContext();
    if (!glCtx) {
        return nullptr;
    }
    return reinterpret_cast<void*>(glCtx->getProcAddress(QByteArray(name)));
}

void VideoWidget::initializeGL() {
    if (!m_engine) {
        return;
    }
    m_engine->initRenderContext(&VideoWidget::getProcAddress, nullptr);
}

void VideoWidget::paintGL() {
    if (!m_engine) {
        return;
    }
    const qreal dpr = devicePixelRatioF();
    const int w = static_cast<int>(width() * dpr);
    const int h = static_cast<int>(height() * dpr);
    m_engine->renderFrame(static_cast<int>(defaultFramebufferObject()), w, h, true);
}

void VideoWidget::resizeGL(int w, int h) {
    Q_UNUSED(w);
    Q_UNUSED(h);
}

void VideoWidget::mouseDoubleClickEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        emit doubleClicked();
        event->accept();
        return;
    }
    QOpenGLWidget::mouseDoubleClickEvent(event);
}

void VideoWidget::contextMenuEvent(QContextMenuEvent* event) {
    emit contextMenuRequested(event->globalPos());
    event->accept();
}

void VideoWidget::dragEnterEvent(QDragEnterEvent* event) {
    if (event->mimeData()->hasUrls() || event->mimeData()->hasText()) {
        event->acceptProposedAction();
    }
}

void VideoWidget::dropEvent(QDropEvent* event) {
    QStringList paths;
    if (event->mimeData()->hasUrls()) {
        for (const QUrl& url : event->mimeData()->urls()) {
            paths.push_back(url.isLocalFile() ? url.toLocalFile() : url.toString());
        }
    } else if (event->mimeData()->hasText()) {
        paths.push_back(event->mimeData()->text().trimmed());
    }

    if (!paths.isEmpty()) {
        emit filesDropped(paths);
        event->acceptProposedAction();
    }
}

} // namespace memi::engine
