#pragma once

#include <QObject>
#include <QPointer>
#include <QProcess>
#include <QString>

namespace memi::engine {

enum class ConvertFormat { Mp4Copy, Mp4H264, MkvCopy, WebmVp9, Mp3Audio, FlacAudio };

/**
 * @brief Converts local media files or records network streams using ffmpeg.
 */
class MediaConverter final : public QObject {
    Q_OBJECT

  public:
    explicit MediaConverter(QObject* parent = nullptr);
    ~MediaConverter() override;

    bool isRunning() const;
    bool start(const QString& inputSource, const QString& outputFile, ConvertFormat format,
               double totalDurationSeconds = 0.0);
    void cancel();

    static QStringList buildFfmpegArgs(const QString& inputSource, const QString& outputFile,
                                       ConvertFormat format);
    static double parseFfmpegTimeSeconds(const QString& line);

  signals:
    void progressChanged(int percent, const QString& statusLine);
    void finished(bool success, const QString& message);

  private:
    QPointer<QProcess> m_process;
    double m_totalDuration = 0.0;
    bool m_cancelled = false;
};

} // namespace memi::engine
