#include "playlist/PlaylistParser.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMap>
#include <QRegularExpression>
#include <QTextStream>

#include <cmath>

namespace memi::playlist {

namespace {
QString resolveItemPath(const QString& rawEntry, const QString& baseDir) {
    const QString trimmed = rawEntry.trimmed();
    if (trimmed.isEmpty()) {
        return {};
    }
    if (trimmed.contains(QStringLiteral("://"))) {
        return trimmed;
    }
    QFileInfo fi(trimmed);
    if (fi.isAbsolute() || baseDir.isEmpty()) {
        return QDir::cleanPath(trimmed);
    }
    return QDir::cleanPath(QDir(baseDir).filePath(trimmed));
}

PlaylistFormat detectFormat(const QString& content, const QString& pathHint) {
    const QString lower = pathHint.toLower();
    if (lower.endsWith(QStringLiteral(".pls"))) {
        return PlaylistFormat::Pls;
    }
    if (lower.endsWith(QStringLiteral(".m3u")) || lower.endsWith(QStringLiteral(".m3u8"))) {
        return PlaylistFormat::M3u;
    }
    if (content.contains(QStringLiteral("[playlist]"), Qt::CaseInsensitive)) {
        return PlaylistFormat::Pls;
    }
    return PlaylistFormat::M3u;
}
} // namespace

bool PlaylistParser::isPlaylistExtension(const QString& filePath) {
    const QString ext = QFileInfo(filePath).suffix().toLower();
    return ext == QStringLiteral("m3u") || ext == QStringLiteral("m3u8") ||
           ext == QStringLiteral("pls");
}

QList<MediaItem> PlaylistParser::parseFile(const QString& filePath, QString* errorOut) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (errorOut) {
            *errorOut = file.errorString();
        }
        return {};
    }
    const QString content = QString::fromUtf8(file.readAll());
    const QString baseDir = QFileInfo(filePath).absolutePath();
    return parseContent(content, baseDir, detectFormat(content, filePath));
}

QList<MediaItem> PlaylistParser::parseContent(const QString& content, const QString& baseDir,
                                              PlaylistFormat format) {
    if (format == PlaylistFormat::Auto) {
        format = detectFormat(content, {});
    }

    QList<MediaItem> items;
    const QStringList lines =
        content.split(QRegularExpression(QStringLiteral("\r\n|\n|\r")), Qt::SkipEmptyParts);

    if (format == PlaylistFormat::Pls) {
        QMap<int, QString> files;
        QMap<int, QString> titles;
        QMap<int, double> lengths;

        static const QRegularExpression rxKey(QStringLiteral(R"(^(File|Title|Length)(\d+)=(.*)$)"),
                                              QRegularExpression::CaseInsensitiveOption);

        for (const QString& rawLine : lines) {
            const QString line = rawLine.trimmed();
            if (line.isEmpty() || line.startsWith(QLatin1Char(';')) ||
                line.startsWith(QLatin1Char('#')) || line.startsWith(QLatin1Char('['))) {
                continue;
            }
            const QRegularExpressionMatch m = rxKey.match(line);
            if (!m.hasMatch()) {
                continue;
            }
            const QString key = m.captured(1).toLower();
            const int idx = m.captured(2).toInt();
            const QString val = m.captured(3).trimmed();
            if (key == QStringLiteral("file")) {
                files.insert(idx, val);
            } else if (key == QStringLiteral("title")) {
                titles.insert(idx, val);
            } else if (key == QStringLiteral("length")) {
                lengths.insert(idx, val.toDouble());
            }
        }

        for (auto it = files.cbegin(); it != files.cend(); ++it) {
            const QString resolved = resolveItemPath(it.value(), baseDir);
            if (!resolved.isEmpty()) {
                items.push_back(MediaItem::fromSource(resolved, titles.value(it.key()),
                                                      lengths.value(it.key(), -1.0)));
            }
        }
        return items;
    }

    // M3U / M3U8
    QString pendingTitle;
    double pendingDuration = -1.0;

    for (const QString& rawLine : lines) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty()) {
            continue;
        }
        if (line.startsWith(QStringLiteral("#EXTM3U"), Qt::CaseInsensitive)) {
            continue;
        }
        if (line.startsWith(QStringLiteral("#EXTINF:"), Qt::CaseInsensitive)) {
            const QString rest = line.mid(8);
            const int commaIdx = rest.indexOf(QLatin1Char(','));
            if (commaIdx >= 0) {
                bool ok = false;
                const double dur = rest.left(commaIdx).trimmed().toDouble(&ok);
                pendingDuration = ok ? dur : -1.0;
                pendingTitle = rest.mid(commaIdx + 1).trimmed();
            } else {
                pendingTitle.clear();
                pendingDuration = -1.0;
            }
            continue;
        }
        if (line.startsWith(QLatin1Char('#'))) {
            continue;
        }

        const QString resolved = resolveItemPath(line, baseDir);
        if (!resolved.isEmpty()) {
            items.push_back(MediaItem::fromSource(resolved, pendingTitle, pendingDuration));
        }
        pendingTitle.clear();
        pendingDuration = -1.0;
    }

    return items;
}

QString PlaylistParser::serializeM3u(const QList<MediaItem>& items) {
    QString out;
    QTextStream ts(&out);
    ts << "#EXTM3U\n";
    for (const MediaItem& item : items) {
        const int durSec =
            item.durationSeconds > 0.0 ? static_cast<int>(std::lround(item.durationSeconds)) : -1;
        const QString title = item.title.isEmpty() ? item.source : item.title;
        ts << "#EXTINF:" << durSec << "," << title << "\n";
        ts << item.source << "\n";
    }
    return out;
}

QString PlaylistParser::serializePls(const QList<MediaItem>& items) {
    QString out;
    QTextStream ts(&out);
    ts << "[playlist]\n";
    for (int i = 0; i < items.size(); ++i) {
        const int n = i + 1;
        const MediaItem& item = items[i];
        const int durSec =
            item.durationSeconds > 0.0 ? static_cast<int>(std::lround(item.durationSeconds)) : -1;
        ts << "File" << n << "=" << item.source << "\n";
        if (!item.title.isEmpty()) {
            ts << "Title" << n << "=" << item.title << "\n";
        }
        ts << "Length" << n << "=" << durSec << "\n";
    }
    ts << "NumberOfEntries=" << items.size() << "\n";
    ts << "Version=2\n";
    return out;
}

bool PlaylistParser::writeFile(const QString& filePath, const QList<MediaItem>& items,
                               PlaylistFormat format, QString* errorOut) {
    if (format == PlaylistFormat::Auto) {
        format = filePath.endsWith(QStringLiteral(".pls"), Qt::CaseInsensitive)
                     ? PlaylistFormat::Pls
                     : PlaylistFormat::M3u;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        if (errorOut) {
            *errorOut = file.errorString();
        }
        return false;
    }

    const QString serialized =
        (format == PlaylistFormat::Pls) ? serializePls(items) : serializeM3u(items);
    const QByteArray utf8 = serialized.toUtf8();
    if (file.write(utf8) != utf8.size()) {
        if (errorOut) {
            *errorOut = file.errorString();
        }
        return false;
    }
    return true;
}

} // namespace memi::playlist
