#include "engine/FramePreviewer.h"

#include <QFileInfo>
#include <QStandardPaths>
#include <QUrl>

#include <chrono>
#include <cmath>

namespace memi::engine {

using namespace std::chrono_literals;

FramePreviewer::FramePreviewer(QObject* parent) : QObject(parent), m_cache(120) {
    m_ffmpegAvailable = !QStandardPaths::findExecutable(QStringLiteral("ffmpeg")).isEmpty();
    m_debounceTimer.setSingleShot(true);
    m_debounceTimer.setInterval(65ms);
    connect(&m_debounceTimer, &QTimer::timeout, this, [this]() {
        if (!m_process && m_queuedBucket >= 0) {
            startNextRequest();
        }
    });
}

FramePreviewer::~FramePreviewer() {
    if (m_process) {
        m_process->kill();
        m_process->waitForFinished(300);
    }
}

int FramePreviewer::bucketSeconds(double seconds) {
    return (seconds < 0.0) ? 0 : static_cast<int>(std::floor(seconds));
}

void FramePreviewer::setSource(const QString& source) {
    if (m_source == source) {
        return;
    }
    m_source = source;
    clearCache();
    m_queuedBucket = -1;
    m_debounceTimer.stop();
    if (m_process) {
        m_process->kill();
    }
}

void FramePreviewer::clearCache() {
    m_cache.clear();
}

void FramePreviewer::requestFrame(double seconds) {
    if (!m_ffmpegAvailable || m_source.isEmpty()) {
        return;
    }

    const QUrl url = QUrl::fromUserInput(m_source);
    const QString localPath = url.isLocalFile() ? url.toLocalFile() : m_source;
    if (!QFileInfo::exists(localPath)) {
        return;
    }

    const int bucket = bucketSeconds(seconds);
    if (const QImage* cached = m_cache.object(bucket)) {
        emit frameReady(bucket, *cached);
        return;
    }

    m_queuedBucket = bucket;
    if (!m_process) {
        m_debounceTimer.start();
    }
}

void FramePreviewer::startNextRequest() {
    if (m_queuedBucket < 0 || m_source.isEmpty() || !m_ffmpegAvailable) {
        return;
    }

    m_activeBucket = m_queuedBucket;
    m_queuedBucket = -1;

    const QUrl url = QUrl::fromUserInput(m_source);
    const QString localPath = url.isLocalFile() ? url.toLocalFile() : m_source;

    auto* proc = new QProcess(this);
    m_process = proc;

    // Input-side fast seek (-ss before -i) with audio/subtitle streams skipped (-an -sn)
    const QStringList args = {
        QStringLiteral("-nostdin"),
        QStringLiteral("-hide_banner"),
        QStringLiteral("-loglevel"),
        QStringLiteral("error"),
        QStringLiteral("-ss"),
        QString::number(m_activeBucket),
        QStringLiteral("-noaccurate_seek"),
        QStringLiteral("-i"),
        localPath,
        QStringLiteral("-an"),
        QStringLiteral("-sn"),
        QStringLiteral("-frames:v"),
        QStringLiteral("1"),
        QStringLiteral("-vf"),
        QStringLiteral("scale=220:-1"),
        QStringLiteral("-f"),
        QStringLiteral("image2pipe"),
        QStringLiteral("-vcodec"),
        QStringLiteral("png"),
        QStringLiteral("pipe:1"),
    };

    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this, proc](int exitCode, QProcess::ExitStatus exitStatus) {
                const int bucket = m_activeBucket;
                m_activeBucket = -1;
                if (exitStatus == QProcess::NormalExit && exitCode == 0) {
                    const QByteArray bytes = proc->readAllStandardOutput();
                    QImage img;
                    if (img.loadFromData(bytes, "PNG") && !img.isNull()) {
                        m_cache.insert(bucket, new QImage(img));
                        emit frameReady(bucket, img);
                    }
                }
                proc->deleteLater();
                m_process = nullptr;
                if (m_queuedBucket >= 0) {
                    startNextRequest();
                }
            });

    proc->start(QStringLiteral("ffmpeg"), args);
}

} // namespace memi::engine
