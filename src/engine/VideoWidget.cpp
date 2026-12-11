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
#include <QWheelEvent>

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

void VideoWidget::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::MiddleButton) {
        emit middleClicked();
        event->accept();
        return;
    }
    if (m_dragMoveEnabled && event->button() == Qt::LeftButton) {
        m_dragging = true;
        m_lastGlobalPos = event->globalPosition().toPoint();
        event->accept();
        return;
    }
    QOpenGLWidget::mousePressEvent(event);
}

void VideoWidget::mouseMoveEvent(QMouseEvent* event) {
    if (m_dragging && m_dragMoveEnabled && (event->buttons() & Qt::LeftButton)) {
        const QPoint cur = event->globalPosition().toPoint();
        const QPoint delta = cur - m_lastGlobalPos;
        m_lastGlobalPos = cur;
        if (!delta.isNull()) {
            emit dragMoveRequested(delta);
        }
        event->accept();
        return;
    }
    QOpenGLWidget::mouseMoveEvent(event);
}

void VideoWidget::mouseReleaseEvent(QMouseEvent* event) {
    if (m_dragging && event->button() == Qt::LeftButton) {
        m_dragging = false;
        event->accept();
        return;
    }
    QOpenGLWidget::mouseReleaseEvent(event);
}

void VideoWidget::mouseDoubleClickEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        emit doubleClicked();
        event->accept();
        return;
    }
    QOpenGLWidget::mouseDoubleClickEvent(event);
}

void VideoWidget::wheelEvent(QWheelEvent* event) {
    QPoint delta = event->angleDelta();
    if (delta.isNull() && !event->pixelDelta().isNull()) {
        delta = event->pixelDelta() * 2;
    }
    if (!delta.isNull()) {
        emit wheelScrolled(delta.y(), delta.x(), event->modifiers());
        event->accept();
        return;
    }
    QOpenGLWidget::wheelEvent(event);
}

void VideoWidget::contextMenuEvent(QContextMenuEvent* event) {
    emit contextMenuRequested(event->globalPos());
    event->accept();
}

void VideoWidget::dragEnterEvent(QDragEnterEvent* event) {
    const bool hasMedia = event->mimeData()->hasUrls() || event->mimeData()->hasText();
    if (hasMedia && (event->possibleActions() & Qt::CopyAction)) {
        event->setDropAction(Qt::CopyAction);
        event->accept();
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
        event->setDropAction(Qt::CopyAction);
        event->accept();
    }
}

} // namespace memi::engine
