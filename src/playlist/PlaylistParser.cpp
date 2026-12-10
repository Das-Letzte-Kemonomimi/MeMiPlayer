#include "playlist/PlaylistParser.h"

#include "app/SourcePrivacy.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMap>
#include <QRegularExpression>
#include <QSet>
#include <QTextStream>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>

#include <algorithm>
#include <cmath>

namespace memi::playlist {

namespace {

[[nodiscard]] QString resolveItemPath(const QString& rawEntry, const QString& baseDir) {
    const QString trimmed = rawEntry.trimmed();
    if (trimmed.isEmpty()) {
        return {};
    }
    if (trimmed.contains(QStringLiteral("://"))) {
        return trimmed;
    }
    const QFileInfo fi(trimmed);
    if (fi.isAbsolute() || baseDir.isEmpty()) {
        return QDir::cleanPath(trimmed);
    }
    return QDir::cleanPath(QDir(baseDir).filePath(trimmed));
}

[[nodiscard]] PlaylistFormat detectFormat(const QString& content, const QString& pathHint) {
    const QString lower = pathHint.toLower();
    if (lower.endsWith(QStringLiteral(".pls"))) {
        return PlaylistFormat::Pls;
    }
    if (lower.endsWith(QStringLiteral(".xspf"))) {
        return PlaylistFormat::Xspf;
    }
    if (lower.endsWith(QStringLiteral(".cue"))) {
        return PlaylistFormat::Cue;
    }
    if (lower.endsWith(QStringLiteral(".asx")) || lower.endsWith(QStringLiteral(".wax")) ||
        lower.endsWith(QStringLiteral(".wvx"))) {
        return PlaylistFormat::Asx;
    }
    if (lower.endsWith(QStringLiteral(".wpl"))) {
        return PlaylistFormat::Wpl;
    }
    if (lower.endsWith(QStringLiteral(".m3u")) || lower.endsWith(QStringLiteral(".m3u8"))) {
        return PlaylistFormat::M3u;
    }
    if (content.contains(QStringLiteral("[playlist]"), Qt::CaseInsensitive)) {
        return PlaylistFormat::Pls;
    }
    if (content.contains(QStringLiteral("<playlist"), Qt::CaseInsensitive) &&
        content.contains(QStringLiteral("xspf"), Qt::CaseInsensitive)) {
        return PlaylistFormat::Xspf;
    }
    if (content.contains(QStringLiteral("<asx"), Qt::CaseInsensitive)) {
        return PlaylistFormat::Asx;
    }
    if (content.contains(QStringLiteral("<?wpl"), Qt::CaseInsensitive) ||
        content.contains(QStringLiteral("<smil"), Qt::CaseInsensitive)) {
        return PlaylistFormat::Wpl;
    }
    static const QRegularExpression rxCueTrack(QStringLiteral(R"rx((?:^|\n)\s*TRACK\s+\d+)rx"),
                                               QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression rxCueFile(QStringLiteral(R"rx((?:^|\n)\s*FILE\s+")rx"),
                                              QRegularExpression::CaseInsensitiveOption);
    if (content.contains(rxCueTrack) && content.contains(rxCueFile)) {
        return PlaylistFormat::Cue;
    }
    return PlaylistFormat::M3u;
}

} // namespace

bool PlaylistParser::isPlaylistExtension(const QString& filePath) {
    const QString ext = QFileInfo(filePath).suffix().toLower();
    return ext == QStringLiteral("m3u") || ext == QStringLiteral("m3u8") ||
           ext == QStringLiteral("pls") || ext == QStringLiteral("xspf") ||
           ext == QStringLiteral("cue") || ext == QStringLiteral("asx") ||
           ext == QStringLiteral("wax") || ext == QStringLiteral("wvx") ||
           ext == QStringLiteral("wpl");
}

PlaylistParseResult PlaylistParser::parseFile(const QString& filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return {.items = {}, .error = file.errorString()};
    }
    const QString content = QString::fromUtf8(file.readAll());
    const QString baseDir = QFileInfo(filePath).absolutePath();
    return {.items = parseContent(content, baseDir, detectFormat(content, filePath)), .error = {}};
}

QList<MediaItem> PlaylistParser::parseContent(const QString& content, const QString& baseDir,
                                              PlaylistFormat format) {
    if (format == PlaylistFormat::Auto) {
        format = detectFormat(content, {});
    }

    QList<MediaItem> items;

    switch (format) {
    case PlaylistFormat::Xspf: {
        QXmlStreamReader xml(content);
        QString location;
        QString title;
        double durationSec = -1.0;
        bool inTrack = false;

        while (!xml.atEnd()) {
            xml.readNext();
            if (xml.isStartElement()) {
                const QString name = xml.name().toString().toLower();
                if (name == QStringLiteral("track")) {
                    inTrack = true;
                    location.clear();
                    title.clear();
                    durationSec = -1.0;
                } else if (inTrack && name == QStringLiteral("location")) {
                    location = xml.readElementText().trimmed();
                    if (location.startsWith(QStringLiteral("file://"), Qt::CaseInsensitive)) {
                        location = QUrl(location).toLocalFile();
                    }
                } else if (inTrack && name == QStringLiteral("title")) {
                    title = xml.readElementText().trimmed();
                } else if (inTrack && name == QStringLiteral("duration")) {
                    bool ok = false;
                    const double ms = xml.readElementText().trimmed().toDouble(&ok);
                    if (ok && ms > 0.0) {
                        durationSec = ms / 1000.0;
                    }
                }
            } else if (xml.isEndElement() &&
                       xml.name().toString().compare(QStringLiteral("track"),
                                                     Qt::CaseInsensitive) == 0) {
                const QString resolved = resolveItemPath(location, baseDir);
                if (!resolved.isEmpty()) {
                    items.push_back(MediaItem::fromSource(resolved, title, durationSec));
                }
                inTrack = false;
            }
        }
        return items;
    }

    case PlaylistFormat::Asx:
    case PlaylistFormat::Wpl: {
        static const QRegularExpression rxHref(
            QStringLiteral(R"rx(<(?:ref|media)\b[^>]*\b(?:href|src)\s*=\s*["']([^"']+)["'])rx"),
            QRegularExpression::CaseInsensitiveOption);
        QSet<QString> seen;
        auto it = rxHref.globalMatch(content);
        while (it.hasNext()) {
            const QRegularExpressionMatch m = it.next();
            const QString resolved = resolveItemPath(m.captured(1), baseDir);
            if (!resolved.isEmpty() && !seen.contains(resolved)) {
                seen.insert(resolved);
                items.push_back(MediaItem::fromSource(resolved));
            }
        }
        return items;
    }

    case PlaylistFormat::Cue: {
        const QStringList lines =
            content.split(QRegularExpression(QStringLiteral("\r\n|\n|\r")), Qt::SkipEmptyParts);
        static const QRegularExpression rxFile(QStringLiteral(R"rx(^\s*FILE\s+"([^"]+)"\s+)rx"),
                                               QRegularExpression::CaseInsensitiveOption);
        static const QRegularExpression rxTitle(QStringLiteral(R"rx(^\s*TITLE\s+"([^"]+)")rx"),
                                                QRegularExpression::CaseInsensitiveOption);
        QString albumTitle;
        QSet<QString> seenFiles;
        bool seenTrack = false;

        for (const QString& line : lines) {
            if (line.trimmed().startsWith(QStringLiteral("TRACK "), Qt::CaseInsensitive)) {
                seenTrack = true;
                continue;
            }
            const auto tm = rxTitle.match(line);
            if (tm.hasMatch() && !seenTrack) {
                albumTitle = tm.captured(1).trimmed();
                continue;
            }
            const auto fm = rxFile.match(line);
            if (fm.hasMatch()) {
                const QString resolved = resolveItemPath(fm.captured(1), baseDir);
                if (!resolved.isEmpty() && !seenFiles.contains(resolved)) {
                    seenFiles.insert(resolved);
                    items.push_back(MediaItem::fromSource(resolved, albumTitle));
                }
            }
        }
        return items;
    }

    case PlaylistFormat::Pls: {
        const QStringList lines =
            content.split(QRegularExpression(QStringLiteral("\r\n|\n|\r")), Qt::SkipEmptyParts);
        QMap<int, QString> files;
        QMap<int, QString> titles;
        QMap<int, double> lengths;

        static const QRegularExpression rxKey(
            QStringLiteral(R"rx(^(File|Title|Length)(\d+)=(.*)$)rx"),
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

    case PlaylistFormat::Auto:
    case PlaylistFormat::M3u: {
        const QStringList lines =
            content.split(QRegularExpression(QStringLiteral("\r\n|\n|\r")), Qt::SkipEmptyParts);
        QString pendingTitle;
        double pendingDuration = -1.0;

        for (const QString& rawLine : lines) {
            const QString line = rawLine.trimmed();
            if (line.isEmpty() || line.startsWith(QStringLiteral("#EXTM3U"), Qt::CaseInsensitive)) {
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

QString PlaylistParser::serializeXspf(const QList<MediaItem>& items) {
    QString out;
    QXmlStreamWriter xml(&out);
    xml.setAutoFormatting(true);
    xml.writeStartDocument();
    xml.writeStartElement(QStringLiteral("playlist"));
    xml.writeAttribute(QStringLiteral("version"), QStringLiteral("1"));
    xml.writeAttribute(QStringLiteral("xmlns"), QStringLiteral("http://xspf.org/ns/0/"));
    xml.writeStartElement(QStringLiteral("trackList"));
    for (const MediaItem& item : items) {
        xml.writeStartElement(QStringLiteral("track"));
        const QString loc =
            item.isNetworkStream ? item.source : QUrl::fromLocalFile(item.source).toString();
        xml.writeTextElement(QStringLiteral("location"), loc);
        if (!item.title.isEmpty()) {
            xml.writeTextElement(QStringLiteral("title"), item.title);
        }
        if (item.durationSeconds > 0.0) {
            xml.writeTextElement(
                QStringLiteral("duration"),
                QString::number(static_cast<qint64>(std::lround(item.durationSeconds * 1000.0))));
        }
        xml.writeEndElement();
    }
    xml.writeEndElement();
    xml.writeEndElement();
    xml.writeEndDocument();
    return out;
}

PlaylistWriteResult PlaylistParser::writeFile(const QString& filePath,
                                              const QList<MediaItem>& items,
                                              PlaylistFormat format) {
    if (std::any_of(items.cbegin(), items.cend(), [](const MediaItem& item) {
            return app::sourceContainsCredentials(item.source);
        })) {
        return {.ok = false,
                .error = QStringLiteral("Refusing to save playlist URLs containing credentials.")};
    }

    if (format == PlaylistFormat::Auto) {
        if (filePath.endsWith(QStringLiteral(".pls"), Qt::CaseInsensitive)) {
            format = PlaylistFormat::Pls;
        } else if (filePath.endsWith(QStringLiteral(".xspf"), Qt::CaseInsensitive)) {
            format = PlaylistFormat::Xspf;
        } else {
            format = PlaylistFormat::M3u;
        }
    }

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        return {.ok = false, .error = file.errorString()};
    }

    QString serialized;
    if (format == PlaylistFormat::Pls) {
        serialized = serializePls(items);
    } else if (format == PlaylistFormat::Xspf) {
        serialized = serializeXspf(items);
    } else {
        serialized = serializeM3u(items);
    }

    const QByteArray utf8 = serialized.toUtf8();
    if (file.write(utf8) != utf8.size()) {
        return {.ok = false, .error = file.errorString()};
    }
    return {.ok = true, .error = {}};
}

} // namespace memi::playlist
