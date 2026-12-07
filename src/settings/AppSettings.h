#pragma once

#include "engine/IPlayerEngine.h"

#include <QObject>
#include <QSettings>
#include <QString>
#include <QStringList>

#include <memory>

namespace memi::settings {

enum class ThemeMode { Dark, Light };

enum class AppLanguage { Polish, English };

/**
 * @brief Persistent application configuration backed by QSettings.
 */
class AppSettings final : public QObject {
    Q_OBJECT

  public:
    explicit AppSettings(QObject* parent = nullptr);
    explicit AppSettings(const QString& iniFilePath, QObject* parent = nullptr);

    ThemeMode theme() const;
    void setTheme(ThemeMode mode);

    AppLanguage language() const;
    void setLanguage(AppLanguage lang);

    int volume() const;
    void setVolume(int volume);

    bool isMuted() const;
    void setMuted(bool muted);

    double speed() const;
    void setSpeed(double speed);

    engine::HwAccelMode hwAccelMode() const;
    void setHwAccelMode(engine::HwAccelMode mode);

    int ytDlpMaxHeight() const;
    void setYtDlpMaxHeight(int maxHeight);

    bool resumePlaybackEnabled() const;
    void setResumePlaybackEnabled(bool enabled);

    bool audioVisualizerEnabled() const;
    void setAudioVisualizerEnabled(bool enabled);

    bool playlistVisible() const;
    void setPlaylistVisible(bool visible);

    QString screenshotDirectory() const;
    void setScreenshotDirectory(const QString& dir);

    engine::VideoFilterSettings videoFilters() const;
    void setVideoFilters(const engine::VideoFilterSettings& filters);

    engine::AudioEqualizerSettings audioEqualizer() const;
    void setAudioEqualizer(const engine::AudioEqualizerSettings& eq);

    engine::SubtitleSettings subtitleSettings() const;
    void setSubtitleSettings(const engine::SubtitleSettings& subs);

    QStringList recentFiles() const;
    void addRecentFile(const QString& path);
    void clearRecentFiles();

    QByteArray mainWindowGeometry() const;
    void setMainWindowGeometry(const QByteArray& geometry);

    void sync();

  private:
    std::unique_ptr<QSettings> m_settings;
};

} // namespace memi::settings
