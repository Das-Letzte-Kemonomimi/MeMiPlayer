#pragma once

#include "engine/IPlayerEngine.h"

#include <QList>
#include <QObject>
#include <QSettings>
#include <QString>
#include <QStringList>

#include <cstdint>
#include <memory>

namespace memi::settings {

enum class ThemeMode : uint8_t {
    Dark = 0,
    Light,
};

enum class ThemePreset : uint8_t {
    CyberKitsune = 0,
    TokyoMidnight,
    SakuraBlossom,
    RetroSynthwave,
    LofiChillroom,
    CrystalLight,
};

enum class UiLayoutMode : uint8_t {
    Wide = 0,
    Centered,
};

enum class AppLanguage : uint8_t {
    Polish = 0,
    English,
};

enum class AppIconStyle : uint8_t {
    LineArt = 0,
    NeonGlow,
};

enum class VolumeOsdPosition : uint8_t {
    TopLeft = 0,
    TopRight,
    Center,
    BottomLeft,
    BottomRight,
};

struct PlaybackBookmark {
    double positionSeconds = 0.0;
    QString label;
};

struct TrackPreferenceSelection {
    bool configured = false;
    bool disabled = false;
    QString language;
    QString title;
    QString codec;
    int ordinal = -1;
};

struct MediaTrackPreferences {
    TrackPreferenceSelection audio;
    TrackPreferenceSelection subtitle;
};

/**
 * @brief Persistent application configuration backed by QSettings.
 */
class AppSettings final : public QObject {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(AppSettings)

  public:
    explicit AppSettings(QObject* parent = nullptr);
    explicit AppSettings(const QString& iniFilePath, QObject* parent = nullptr);

    [[nodiscard]] ThemeMode theme() const;
    void setTheme(ThemeMode mode);

    [[nodiscard]] ThemePreset themePreset() const;
    void setThemePreset(ThemePreset preset);

    [[nodiscard]] UiLayoutMode layoutMode() const;
    void setLayoutMode(UiLayoutMode mode);

    [[nodiscard]] AppIconStyle iconStyle() const;
    void setIconStyle(AppIconStyle style);
    [[nodiscard]] static QString iconResourcePath(AppIconStyle style);

    [[nodiscard]] AppLanguage language() const;
    void setLanguage(AppLanguage lang);

    [[nodiscard]] int volume() const;
    void setVolume(int volume);
    [[nodiscard]] VolumeOsdPosition volumeOsdPosition() const;
    void setVolumeOsdPosition(VolumeOsdPosition position);

    [[nodiscard]] bool isMuted() const;
    void setMuted(bool muted);

    [[nodiscard]] double speed() const;
    void setSpeed(double speed);

    [[nodiscard]] engine::HwAccelMode hwAccelMode() const;
    void setHwAccelMode(engine::HwAccelMode mode);

    [[nodiscard]] int ytDlpMaxHeight() const;
    void setYtDlpMaxHeight(int maxHeight);

    [[nodiscard]] QString jellyfinServerUrl() const;
    void setJellyfinServerUrl(const QString& url);
    [[nodiscard]] QString navidromeServerUrl() const;
    void setNavidromeServerUrl(const QString& url);

    [[nodiscard]] bool resumePlaybackEnabled() const;
    void setResumePlaybackEnabled(bool enabled);

    [[nodiscard]] bool gaplessPlaybackEnabled() const;
    void setGaplessPlaybackEnabled(bool enabled);

    [[nodiscard]] bool rememberTrackPreferencesEnabled() const;
    void setRememberTrackPreferencesEnabled(bool enabled);
    [[nodiscard]] MediaTrackPreferences trackPreferencesForFolder(const QString& folder) const;
    void setTrackPreferencesForFolder(const QString& folder,
                                      const MediaTrackPreferences& preferences);

    [[nodiscard]] bool audioVisualizerEnabled() const;
    void setAudioVisualizerEnabled(bool enabled);

    [[nodiscard]] bool playlistVisible() const;
    void setPlaylistVisible(bool visible);

    [[nodiscard]] QString screenshotDirectory() const;
    void setScreenshotDirectory(const QString& dir);

    [[nodiscard]] engine::VideoFilterSettings videoFilters() const;
    void setVideoFilters(const engine::VideoFilterSettings& filters);

    [[nodiscard]] engine::AudioEqualizerSettings audioEqualizer() const;
    void setAudioEqualizer(const engine::AudioEqualizerSettings& eq);

    [[nodiscard]] engine::SubtitleSettings subtitleSettings() const;
    void setSubtitleSettings(const engine::SubtitleSettings& subs);

    [[nodiscard]] QStringList recentFiles() const;
    void addRecentFile(const QString& path);
    void clearRecentFiles();
    [[nodiscard]] QStringList libraryFolders() const;
    void setLibraryFolders(const QStringList& folders);
    [[nodiscard]] QList<PlaybackBookmark> playbackBookmarks(const QString& source) const;
    void addPlaybackBookmark(const QString& source, const PlaybackBookmark& bookmark);
    void clearPlaybackBookmarks(const QString& source);

    [[nodiscard]] QByteArray mainWindowGeometry() const;
    void setMainWindowGeometry(const QByteArray& geometry);

    [[nodiscard]] bool autoUpdateCheckEnabled() const;
    void setAutoUpdateCheckEnabled(bool enabled);

    [[nodiscard]] qint64 lastUpdateCheckUnix() const;
    void setLastUpdateCheckUnix(qint64 timestamp);

    [[nodiscard]] QString skippedUpdateVersion() const;
    void setSkippedUpdateVersion(const QString& version);

    [[nodiscard]] QString cachedUpdateJson() const;
    void setCachedUpdateJson(const QString& json);

    void sync();

  private:
    std::unique_ptr<QSettings> m_settings;
};

} // namespace memi::settings
