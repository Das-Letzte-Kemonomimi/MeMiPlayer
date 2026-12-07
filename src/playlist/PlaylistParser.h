#pragma once

#include "playlist/MediaItem.h"

#include <QList>
#include <QString>

namespace memi::playlist {

enum class PlaylistFormat { Auto, M3u, Pls, Xspf, Cue, Asx, Wpl };

/**
 * @brief Reads and writes M3U/M3U8, PLS, XSPF, CUE, ASX, and WPL playlists.
 */
class PlaylistParser {
  public:
    static QList<MediaItem> parseFile(const QString& filePath, QString* errorOut = nullptr);
    static QList<MediaItem> parseContent(const QString& content, const QString& baseDir = {},
                                         PlaylistFormat format = PlaylistFormat::Auto);

    static bool writeFile(const QString& filePath, const QList<MediaItem>& items,
                          PlaylistFormat format = PlaylistFormat::Auto,
                          QString* errorOut = nullptr);
    static QString serializeM3u(const QList<MediaItem>& items);
    static QString serializePls(const QList<MediaItem>& items);
    static QString serializeXspf(const QList<MediaItem>& items);

    static bool isPlaylistExtension(const QString& filePath);
};

} // namespace memi::playlist
