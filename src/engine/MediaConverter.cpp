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

QStringList MediaConverter::buildFfmpegArgs(const QString& inputSource, const QString& outputFile,
                                            ConvertFormat format) {
    QStringList args = {
        QStringLiteral("-nostdin"), QStringLiteral("-y"), QStringLiteral("-hide_banner"),
        QStringLiteral("-i"),       inputSource,
    };

    switch (format) {
    case ConvertFormat::Mp4Copy:
        args << QStringLiteral("-c") << QStringLiteral("copy") << QStringLiteral("-movflags")
             << QStringLiteral("+faststart");
        break;
    case ConvertFormat::Mp4H264:
        args << QStringLiteral("-c:v") << QStringLiteral("libx264") << QStringLiteral("-preset")
             << QStringLiteral("medium") << QStringLiteral("-crf") << QStringLiteral("20")
             << QStringLiteral("-c:a") << QStringLiteral("aac") << QStringLiteral("-b:a")
             << QStringLiteral("192k") << QStringLiteral("-movflags")
             << QStringLiteral("+faststart");
        break;
    case ConvertFormat::MkvCopy:
        args << QStringLiteral("-c") << QStringLiteral("copy");
        break;
    case ConvertFormat::WebmVp9:
        args << QStringLiteral("-c:v") << QStringLiteral("libvpx-vp9") << QStringLiteral("-crf")
             << QStringLiteral("30") << QStringLiteral("-b:v") << QStringLiteral("0")
             << QStringLiteral("-c:a") << QStringLiteral("libopus") << QStringLiteral("-b:a")
             << QStringLiteral("128k");
        break;
    case ConvertFormat::Mp3Audio:
        args << QStringLiteral("-vn") << QStringLiteral("-c:a") << QStringLiteral("libmp3lame")
             << QStringLiteral("-q:a") << QStringLiteral("2");
        break;
    case ConvertFormat::FlacAudio:
        args << QStringLiteral("-vn") << QStringLiteral("-c:a") << QStringLiteral("flac");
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
                           ConvertFormat format, double totalDurationSeconds) {
    if (isRunning()) {
        return false;
    }
    if (QStandardPaths::findExecutable(QStringLiteral("ffmpeg")).isEmpty()) {
        emit finished(false, QStringLiteral("ffmpeg executable not found in PATH."));
        return false;
    }

    QDir().mkpath(QFileInfo(outputFile).absolutePath());
    m_totalDuration = totalDurationSeconds;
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

    proc->start(QStringLiteral("ffmpeg"), buildFfmpegArgs(inputSource, outputFile, format));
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
