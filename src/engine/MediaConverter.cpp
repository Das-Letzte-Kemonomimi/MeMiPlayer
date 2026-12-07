#include "engine/MediaConverter.h"

#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStandardPaths>

#include <algorithm>

namespace memi::engine {

MediaConverter::MediaConverter(QObject* parent) : QObject(parent) {}

MediaConverter::~MediaConverter() {
    cancel();
}

bool MediaConverter::isRunning() const {
    return m_process && m_process->state() != QProcess::NotRunning;
}

QList<ConvertFormatSpec> MediaConverter::allFormats() {
    return {
        {ConvertFormat::Mp4Copy, ConvertCategory::Video, QStringLiteral("mp4_copy"),
         QStringLiteral("MP4 (Fast Remux / Copy)"), QStringLiteral("mp4")},
        {ConvertFormat::Mp4H264, ConvertCategory::Video, QStringLiteral("mp4_h264"),
         QStringLiteral("MP4 (H.264 + AAC)"), QStringLiteral("mp4")},
        {ConvertFormat::Mp4Hevc, ConvertCategory::Video, QStringLiteral("mp4_hevc"),
         QStringLiteral("MP4 (H.265 / HEVC + AAC)"), QStringLiteral("mp4")},
        {ConvertFormat::MkvCopy, ConvertCategory::Video, QStringLiteral("mkv_copy"),
         QStringLiteral("MKV (Lossless Remux)"), QStringLiteral("mkv")},
        {ConvertFormat::MkvAv1, ConvertCategory::Video, QStringLiteral("mkv_av1"),
         QStringLiteral("MKV (AV1 + Opus)"), QStringLiteral("mkv")},
        {ConvertFormat::WebmVp9, ConvertCategory::Video, QStringLiteral("webm_vp9"),
         QStringLiteral("WebM (VP9 + Opus)"), QStringLiteral("webm")},
        {ConvertFormat::MovProRes, ConvertCategory::Video, QStringLiteral("mov_prores"),
         QStringLiteral("MOV (Apple ProRes 422)"), QStringLiteral("mov")},
        {ConvertFormat::GifAnim, ConvertCategory::Video, QStringLiteral("gif"),
         QStringLiteral("GIF (Animated Clip)"), QStringLiteral("gif")},

        {ConvertFormat::Mp3Audio, ConvertCategory::Audio, QStringLiteral("mp3"),
         QStringLiteral("MP3 Audio"), QStringLiteral("mp3")},
        {ConvertFormat::AacAudio, ConvertCategory::Audio, QStringLiteral("m4a_aac"),
         QStringLiteral("M4A / AAC Audio"), QStringLiteral("m4a")},
        {ConvertFormat::FlacAudio, ConvertCategory::Audio, QStringLiteral("flac"),
         QStringLiteral("FLAC (Lossless)"), QStringLiteral("flac")},
        {ConvertFormat::OpusAudio, ConvertCategory::Audio, QStringLiteral("opus"),
         QStringLiteral("Opus Audio"), QStringLiteral("opus")},
        {ConvertFormat::OggVorbis, ConvertCategory::Audio, QStringLiteral("ogg"),
         QStringLiteral("OGG Vorbis"), QStringLiteral("ogg")},
        {ConvertFormat::WavAudio, ConvertCategory::Audio, QStringLiteral("wav"),
         QStringLiteral("WAV (PCM Uncompressed)"), QStringLiteral("wav")},
        {ConvertFormat::AlacAudio, ConvertCategory::Audio, QStringLiteral("m4a_alac"),
         QStringLiteral("M4A / ALAC (Apple Lossless)"), QStringLiteral("m4a")},
    };
}

ConvertFormatSpec MediaConverter::specFor(ConvertFormat format) {
    for (const auto& spec : allFormats()) {
        if (spec.format == format) {
            return spec;
        }
    }
    return allFormats().first();
}

QString MediaConverter::replaceExtension(const QString& filePath, const QString& newExtension) {
    if (filePath.trimmed().isEmpty() || newExtension.trimmed().isEmpty()) {
        return filePath;
    }
    const QFileInfo fi(filePath);
    const QString dir = fi.path();
    const QString base =
        fi.completeBaseName().isEmpty() ? QStringLiteral("output") : fi.completeBaseName();
    if (dir == QStringLiteral(".")) {
        return QStringLiteral("%1.%2").arg(base, newExtension);
    }
    return QDir(dir).filePath(QStringLiteral("%1.%2").arg(base, newExtension));
}

QStringList MediaConverter::buildFfmpegArgs(const QString& inputSource, const QString& outputFile,
                                            ConvertFormat format, ConvertQuality quality,
                                            double startSeconds, double endSeconds) {
    QStringList args = {
        QStringLiteral("-nostdin"),
        QStringLiteral("-y"),
        QStringLiteral("-hide_banner"),
    };
    const double effectiveStart = (startSeconds > 0.0) ? startSeconds : 0.0;
    if (startSeconds > 0.0) {
        args << QStringLiteral("-ss") << QString::number(startSeconds, 'f', 3);
    }
    args << QStringLiteral("-i") << inputSource;
    if (endSeconds > effectiveStart) {
        args << QStringLiteral("-t") << QString::number(endSeconds - effectiveStart, 'f', 3);
    }

    const QString h264Crf =
        (quality == ConvertQuality::High)
            ? QStringLiteral("17")
            : (quality == ConvertQuality::Fast ? QStringLiteral("24") : QStringLiteral("20"));
    const QString h264Preset = (quality == ConvertQuality::High)
                                   ? QStringLiteral("slow")
                                   : (quality == ConvertQuality::Fast ? QStringLiteral("veryfast")
                                                                      : QStringLiteral("medium"));
    const QString audioBitrate =
        (quality == ConvertQuality::High)
            ? QStringLiteral("320k")
            : (quality == ConvertQuality::Fast ? QStringLiteral("128k") : QStringLiteral("192k"));

    switch (format) {
    case ConvertFormat::Mp4Copy:
        args << QStringLiteral("-c") << QStringLiteral("copy") << QStringLiteral("-movflags")
             << QStringLiteral("+faststart");
        break;
    case ConvertFormat::Mp4H264:
        args << QStringLiteral("-c:v") << QStringLiteral("libx264") << QStringLiteral("-preset")
             << h264Preset << QStringLiteral("-crf") << h264Crf << QStringLiteral("-pix_fmt")
             << QStringLiteral("yuv420p") << QStringLiteral("-c:a") << QStringLiteral("aac")
             << QStringLiteral("-b:a") << audioBitrate << QStringLiteral("-movflags")
             << QStringLiteral("+faststart");
        break;
    case ConvertFormat::Mp4Hevc: {
        const QString hevcCrf =
            (quality == ConvertQuality::High)
                ? QStringLiteral("20")
                : (quality == ConvertQuality::Fast ? QStringLiteral("27") : QStringLiteral("23"));
        args << QStringLiteral("-c:v") << QStringLiteral("libx265") << QStringLiteral("-preset")
             << h264Preset << QStringLiteral("-crf") << hevcCrf << QStringLiteral("-tag:v")
             << QStringLiteral("hvc1") << QStringLiteral("-c:a") << QStringLiteral("aac")
             << QStringLiteral("-b:a") << audioBitrate << QStringLiteral("-movflags")
             << QStringLiteral("+faststart");
        break;
    }
    case ConvertFormat::MkvCopy:
        args << QStringLiteral("-c") << QStringLiteral("copy");
        break;
    case ConvertFormat::MkvAv1: {
        const QString av1Crf =
            (quality == ConvertQuality::High)
                ? QStringLiteral("24")
                : (quality == ConvertQuality::Fast ? QStringLiteral("36") : QStringLiteral("30"));
        args << QStringLiteral("-c:v") << QStringLiteral("libsvtav1") << QStringLiteral("-crf")
             << av1Crf << QStringLiteral("-c:a") << QStringLiteral("libopus")
             << QStringLiteral("-b:a") << audioBitrate;
        break;
    }
    case ConvertFormat::WebmVp9: {
        const QString vp9Crf =
            (quality == ConvertQuality::High)
                ? QStringLiteral("24")
                : (quality == ConvertQuality::Fast ? QStringLiteral("35") : QStringLiteral("30"));
        args << QStringLiteral("-c:v") << QStringLiteral("libvpx-vp9") << QStringLiteral("-crf")
             << vp9Crf << QStringLiteral("-b:v") << QStringLiteral("0") << QStringLiteral("-c:a")
             << QStringLiteral("libopus") << QStringLiteral("-b:a") << audioBitrate;
        break;
    }
    case ConvertFormat::MovProRes:
        args << QStringLiteral("-c:v") << QStringLiteral("prores_ks")
             << QStringLiteral("-profile:v")
             << (quality == ConvertQuality::High ? QStringLiteral("3") : QStringLiteral("2"))
             << QStringLiteral("-c:a") << QStringLiteral("pcm_s16le");
        break;
    case ConvertFormat::GifAnim:
        args << QStringLiteral("-vf")
             << QStringLiteral("fps=15,scale=640:-1:flags=lanczos,split[s0][s1];[s0]palettegen["
                               "p];[s1][p]paletteuse")
             << QStringLiteral("-loop") << QStringLiteral("0");
        break;
    case ConvertFormat::Mp3Audio:
        args << QStringLiteral("-vn") << QStringLiteral("-c:a") << QStringLiteral("libmp3lame")
             << QStringLiteral("-b:a") << audioBitrate;
        break;
    case ConvertFormat::AacAudio:
        args << QStringLiteral("-vn") << QStringLiteral("-c:a") << QStringLiteral("aac")
             << QStringLiteral("-b:a") << audioBitrate << QStringLiteral("-movflags")
             << QStringLiteral("+faststart");
        break;
    case ConvertFormat::FlacAudio:
        args << QStringLiteral("-vn") << QStringLiteral("-c:a") << QStringLiteral("flac")
             << QStringLiteral("-compression_level")
             << (quality == ConvertQuality::High ? QStringLiteral("8") : QStringLiteral("5"));
        break;
    case ConvertFormat::OpusAudio:
        args << QStringLiteral("-vn") << QStringLiteral("-c:a") << QStringLiteral("libopus")
             << QStringLiteral("-b:a") << audioBitrate;
        break;
    case ConvertFormat::OggVorbis:
        args << QStringLiteral("-vn") << QStringLiteral("-c:a") << QStringLiteral("libvorbis")
             << QStringLiteral("-q:a")
             << (quality == ConvertQuality::High
                     ? QStringLiteral("8")
                     : (quality == ConvertQuality::Fast ? QStringLiteral("4")
                                                        : QStringLiteral("6")));
        break;
    case ConvertFormat::WavAudio:
        args << QStringLiteral("-vn") << QStringLiteral("-c:a") << QStringLiteral("pcm_s16le");
        break;
    case ConvertFormat::AlacAudio:
        args << QStringLiteral("-vn") << QStringLiteral("-c:a") << QStringLiteral("alac");
        break;
    }

    args << outputFile;
    return args;
}

double MediaConverter::parseFfmpegTimeSeconds(const QString& line) {
    static const QRegularExpression rx(QStringLiteral(R"rx(time=(\d+):(\d+):(\d+(?:\.\d+)?))rx"));
    const QRegularExpressionMatch match = rx.match(line);
    if (!match.hasMatch()) {
        return -1.0;
    }
    const double hours = match.captured(1).toDouble();
    const double mins = match.captured(2).toDouble();
    const double secs = match.captured(3).toDouble();
    return hours * 3600.0 + mins * 60.0 + secs;
}

bool MediaConverter::start(const QString& inputSource, const QString& outputFile,
                           ConvertFormat format, ConvertQuality quality,
                           double totalDurationSeconds, double startSeconds, double endSeconds) {
    if (isRunning()) {
        return false;
    }
    if (QStandardPaths::findExecutable(QStringLiteral("ffmpeg")).isEmpty()) {
        emit finished(false, QStringLiteral("ffmpeg executable not found in PATH."));
        return false;
    }

    QDir().mkpath(QFileInfo(outputFile).absolutePath());
    const double startClamped = (startSeconds > 0.0) ? startSeconds : 0.0;
    m_totalDuration =
        (endSeconds > startClamped) ? (endSeconds - startClamped) : totalDurationSeconds;
    m_cancelled = false;

    auto* proc = new QProcess(this);
    m_process = proc;
    proc->setProcessChannelMode(QProcess::MergedChannels);

    connect(proc, &QProcess::readyReadStandardOutput, this, [this, proc]() {
        const QString text = QString::fromUtf8(proc->readAllStandardOutput());
        const QStringList lines =
            text.split(QRegularExpression(QStringLiteral("[\r\n]+")), Qt::SkipEmptyParts);
        for (const QString& line : lines) {
            const double t = parseFfmpegTimeSeconds(line);
            if (t >= 0.0) {
                int pct = 0;
                if (m_totalDuration > 0.1) {
                    pct = (std::clamp)(static_cast<int>((t / m_totalDuration) * 100.0), 0, 99);
                }
                emit progressChanged(pct, line.trimmed());
            }
        }
    });

    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this, proc, outputFile](int exitCode, QProcess::ExitStatus exitStatus) {
                const bool ok = !m_cancelled && exitStatus == QProcess::NormalExit && exitCode == 0;
                const QString msg =
                    m_cancelled ? QStringLiteral("Cancelled.")
                                : (ok ? outputFile
                                      : QStringLiteral("ffmpeg exited with code %1").arg(exitCode));
                proc->deleteLater();
                m_process = nullptr;
                if (ok) {
                    emit progressChanged(100, QStringLiteral("Done"));
                }
                emit finished(ok, msg);
            });

    proc->start(QStringLiteral("ffmpeg"), buildFfmpegArgs(inputSource, outputFile, format, quality,
                                                          startSeconds, endSeconds));
    return proc->waitForStarted(3000);
}

void MediaConverter::cancel() {
    if (isRunning()) {
        m_cancelled = true;
        m_process->kill();
        m_process->waitForFinished(1000);
    }
}

} // namespace memi::engine
