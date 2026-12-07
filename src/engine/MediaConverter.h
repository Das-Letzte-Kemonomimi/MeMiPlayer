#pragma once

#include <QList>
#include <QObject>
#include <QPointer>
#include <QProcess>
#include <QString>

#include <cstdint>

namespace memi::engine {

enum class ConvertCategory : uint8_t {
    Video = 0,
    Audio,
};

enum class ConvertFormat : uint8_t {
    Mp4Copy = 0,
    Mp4H264,
    Mp4Hevc,
    MkvCopy,
    MkvAv1,
    WebmVp9,
    MovProRes,
    GifAnim,
    Mp3Audio,
    AacAudio,
    FlacAudio,
    OpusAudio,
    OggVorbis,
    WavAudio,
    AlacAudio,
};

enum class ConvertQuality : uint8_t {
    Fast = 0,
    Balanced,
    High,
};

struct ConvertFormatSpec {
    ConvertFormat format = ConvertFormat::Mp4H264;
    ConvertCategory category = ConvertCategory::Video;
    QString id;
    QString label;
    QString extension;
};

/**
 * @brief Converts local media files or records network streams using ffmpeg across 15+ video and
 *        audio formats.
 */
class MediaConverter final : public QObject {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(MediaConverter)

  public:
    explicit MediaConverter(QObject* parent = nullptr);
    ~MediaConverter() override;

    [[nodiscard]] bool isRunning() const;
    bool start(const QString& inputSource, const QString& outputFile, ConvertFormat format,
               ConvertQuality quality = ConvertQuality::Balanced, double totalDurationSeconds = 0.0,
               double startSeconds = -1.0, double endSeconds = -1.0);
    void cancel();

    [[nodiscard]] static QList<ConvertFormatSpec> allFormats();
    [[nodiscard]] static ConvertFormatSpec specFor(ConvertFormat format);
    [[nodiscard]] static QString replaceExtension(const QString& filePath,
                                                  const QString& newExtension);
    [[nodiscard]] static QStringList
    buildFfmpegArgs(const QString& inputSource, const QString& outputFile, ConvertFormat format,
                    ConvertQuality quality = ConvertQuality::Balanced, double startSeconds = -1.0,
                    double endSeconds = -1.0);
    [[nodiscard]] static double parseFfmpegTimeSeconds(const QString& line);

  signals:
    void progressChanged(int percent, const QString& statusLine);
    void finished(bool success, const QString& message);

  private:
    QPointer<QProcess> m_process;
    double m_totalDuration = 0.0;
    bool m_cancelled = false;
};

} // namespace memi::engine
