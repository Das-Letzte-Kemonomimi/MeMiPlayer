#pragma once

#include <QCache>
#include <QImage>
#include <QObject>
#include <QPointer>
#include <QProcess>
#include <QString>
#include <QTimer>

namespace memi::engine {

/**
 * @brief Asynchronous thumbnail frame extractor for seek bar hover previews using ffmpeg.
 */
class FramePreviewer final : public QObject {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(FramePreviewer)

  public:
    explicit FramePreviewer(QObject* parent = nullptr);
    ~FramePreviewer() override;

    void setSource(const QString& source);
    void requestFrame(double seconds);
    void clearCache();

    [[nodiscard]] static int bucketSeconds(double seconds);

  signals:
    void frameReady(int bucketSec, const QImage& image);

  private:
    void startNextRequest();

    QString m_source;
    QCache<int, QImage> m_cache;
    QPointer<QProcess> m_process;
    QTimer m_debounceTimer;
    int m_activeBucket = -1;
    int m_queuedBucket = -1;
    bool m_ffmpegAvailable = true;
};

} // namespace memi::engine
