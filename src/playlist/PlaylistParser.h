#pragma once

#include "playlist/MediaItem.h"

#include <QList>
#include <QString>

#include <cstdint>

namespace memi::playlist {

enum class PlaylistFormat : uint8_t {
    Auto = 0,
    M3u,
    Pls,
    Xspf,
    Cue,
    Asx,
    Wpl,
};

struct PlaylistParseResult {
    QList<MediaItem> items;
    QString error;

    [[nodiscard]] bool isOk() const noexcept { return error.isEmpty(); }
};

struct PlaylistWriteResult {
    bool ok = false;
    QString error;
};

/**
 * @brief Reads and writes M3U/M3U8, PLS, XSPF, CUE, ASX, and WPL playlists.
 */
class PlaylistParser {
  public:
    [[nodiscard]] static PlaylistParseResult parseFile(const QString& filePath);
    [[nodiscard]] static QList<MediaItem>
    parseContent(const QString& content, const QString& baseDir = {},
                 PlaylistFormat format = PlaylistFormat::Auto);

    [[nodiscard]] static PlaylistWriteResult
    writeFile(const QString& filePath, const QList<MediaItem>& items,
              PlaylistFormat format = PlaylistFormat::Auto);
    [[nodiscard]] static QString serializeM3u(const QList<MediaItem>& items);
    [[nodiscard]] static QString serializePls(const QList<MediaItem>& items);
    [[nodiscard]] static QString serializeXspf(const QList<MediaItem>& items);

    [[nodiscard]] static bool isPlaylistExtension(const QString& filePath);
};

} // namespace memi::playlist
