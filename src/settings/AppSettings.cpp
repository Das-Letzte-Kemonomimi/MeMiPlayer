#include "settings/AppSettings.h"

#include "app/SourcePrivacy.h"

#include <QCryptographicHash>
#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QUrl>

#include <algorithm>

namespace memi::settings {

namespace {
constexpr int kMaxRecentFiles = 15;

QString hashedKey(const QString& value) {
    return QString::fromLatin1(
        QCryptographicHash::hash(value.toUtf8(), QCryptographicHash::Sha256).toHex());
}

QJsonObject trackPreferenceToJson(const TrackPreferenceSelection& preference) {
    return {{QStringLiteral("configured"), preference.configured},
            {QStringLiteral("disabled"), preference.disabled},
            {QStringLiteral("language"), preference.language},
            {QStringLiteral("title"), preference.title},
            {QStringLiteral("codec"), preference.codec},
            {QStringLiteral("ordinal"), preference.ordinal}};
}

TrackPreferenceSelection trackPreferenceFromJson(const QJsonValue& value) {
    const QJsonObject object = value.toObject();
    TrackPreferenceSelection preference;
    preference.configured = object.value(QStringLiteral("configured")).toBool();
    preference.disabled = object.value(QStringLiteral("disabled")).toBool();
    preference.language = object.value(QStringLiteral("language")).toString();
    preference.title = object.value(QStringLiteral("title")).toString();
    preference.codec = object.value(QStringLiteral("codec")).toString();
    preference.ordinal = object.value(QStringLiteral("ordinal")).toInt(-1);
    if (preference.ordinal < 0) {
        preference.ordinal = -1;
    }
    return preference;
}

QString sanitizedServerUrl(const QString& value) {
    const QUrl url = QUrl::fromUserInput(value.trimmed());
    if (!url.isValid() || url.host().isEmpty() ||
        (url.scheme() != QStringLiteral("http") && url.scheme() != QStringLiteral("https"))) {
        return {};
    }

    QUrl sanitized = url;
    sanitized.setUserInfo(QString{});
    sanitized.setQuery(QString{});
    sanitized.setFragment(QString{});
    return sanitized.toString(QUrl::FullyEncoded);
}
} // namespace

AppSettings::AppSettings(QObject* parent)
    : QObject(parent), m_settings(std::make_unique<QSettings>(QStringLiteral("MeMiPlayer"),
                                                              QStringLiteral("MeMiPlayer"))) {}

AppSettings::AppSettings(const QString& iniFilePath, QObject* parent)
    : QObject(parent), m_settings(std::make_unique<QSettings>(iniFilePath, QSettings::IniFormat)) {}

ThemeMode AppSettings::theme() const {
    if (themePreset() == ThemePreset::CrystalLight) {
        return ThemeMode::Light;
    }
    return m_settings->value(QStringLiteral("ui/theme"), QStringLiteral("dark")).toString() ==
                   QStringLiteral("light")
               ? ThemeMode::Light
               : ThemeMode::Dark;
}

void AppSettings::setTheme(ThemeMode mode) {
    m_settings->setValue(QStringLiteral("ui/theme"), mode == ThemeMode::Light
                                                         ? QStringLiteral("light")
                                                         : QStringLiteral("dark"));
    if (mode == ThemeMode::Light) {
        m_settings->setValue(QStringLiteral("ui/theme_preset"),
                             static_cast<int>(ThemePreset::CrystalLight));
    } else if (themePreset() == ThemePreset::CrystalLight) {
        m_settings->setValue(QStringLiteral("ui/theme_preset"),
                             static_cast<int>(ThemePreset::CyberKitsune));
    }
}

ThemePreset AppSettings::themePreset() const {
    const QVariant raw = m_settings->value(QStringLiteral("ui/theme_preset"));
    if (raw.isValid()) {
        const int idx = raw.toInt();
        if (idx >= 0 && idx <= static_cast<int>(ThemePreset::CrystalLight)) {
            return static_cast<ThemePreset>(idx);
        }
    }
    return m_settings->value(QStringLiteral("ui/theme"), QStringLiteral("dark")).toString() ==
                   QStringLiteral("light")
               ? ThemePreset::CrystalLight
               : ThemePreset::CyberKitsune;
}

void AppSettings::setThemePreset(ThemePreset preset) {
    m_settings->setValue(QStringLiteral("ui/theme_preset"), static_cast<int>(preset));
    m_settings->setValue(QStringLiteral("ui/theme"), preset == ThemePreset::CrystalLight
                                                         ? QStringLiteral("light")
                                                         : QStringLiteral("dark"));
}

UiLayoutMode AppSettings::layoutMode() const {
    return m_settings->value(QStringLiteral("ui/layout_mode"), QStringLiteral("wide")).toString() ==
                   QStringLiteral("centered")
               ? UiLayoutMode::Centered
               : UiLayoutMode::Wide;
}

void AppSettings::setLayoutMode(UiLayoutMode mode) {
    m_settings->setValue(QStringLiteral("ui/layout_mode"), mode == UiLayoutMode::Centered
                                                               ? QStringLiteral("centered")
                                                               : QStringLiteral("wide"));
}

AppIconStyle AppSettings::iconStyle() const {
    return m_settings->value(QStringLiteral("ui/icon_style"), QStringLiteral("lineout"))
                       .toString() == QStringLiteral("glow")
               ? AppIconStyle::NeonGlow
               : AppIconStyle::LineArt;
}

void AppSettings::setIconStyle(AppIconStyle style) {
    m_settings->setValue(QStringLiteral("ui/icon_style"), style == AppIconStyle::NeonGlow
                                                              ? QStringLiteral("glow")
                                                              : QStringLiteral("lineout"));
}

QString AppSettings::iconResourcePath(AppIconStyle style) {
    return (style == AppIconStyle::NeonGlow) ? QStringLiteral(":/icons/memiplayer_glow.png")
                                             : QStringLiteral(":/icons/memiplayer_lineout.svg");
}

AppLanguage AppSettings::language() const {
    const QString code =
        m_settings->value(QStringLiteral("ui/language"), QStringLiteral("en")).toString();
    return code == QStringLiteral("pl") ? AppLanguage::Polish : AppLanguage::English;
}

void AppSettings::setLanguage(AppLanguage lang) {
    m_settings->setValue(QStringLiteral("ui/language"), lang == AppLanguage::English
                                                            ? QStringLiteral("en")
                                                            : QStringLiteral("pl"));
}

int AppSettings::volume() const {
    return (std::clamp)(m_settings->value(QStringLiteral("playback/volume"), 100).toInt(), 0, 150);
}

void AppSettings::setVolume(int volume) {
    m_settings->setValue(QStringLiteral("playback/volume"), (std::clamp)(volume, 0, 150));
}

VolumeOsdPosition AppSettings::volumeOsdPosition() const {
    const int value = m_settings
                          ->value(QStringLiteral("ui/volume_osd_position"),
                                  static_cast<int>(VolumeOsdPosition::TopRight))
                          .toInt();
    if (value < 0 || value > static_cast<int>(VolumeOsdPosition::BottomRight)) {
        return VolumeOsdPosition::TopRight;
    }
    return static_cast<VolumeOsdPosition>(value);
}

void AppSettings::setVolumeOsdPosition(VolumeOsdPosition position) {
    m_settings->setValue(QStringLiteral("ui/volume_osd_position"), static_cast<int>(position));
}

bool AppSettings::isMuted() const {
    return m_settings->value(QStringLiteral("playback/muted"), false).toBool();
}

void AppSettings::setMuted(bool muted) {
    m_settings->setValue(QStringLiteral("playback/muted"), muted);
}

double AppSettings::speed() const {
    return (std::clamp)(m_settings->value(QStringLiteral("playback/speed"), 1.0).toDouble(), 0.25,
                        4.0);
}

void AppSettings::setSpeed(double speed) {
    m_settings->setValue(QStringLiteral("playback/speed"), (std::clamp)(speed, 0.25, 4.0));
}

engine::HwAccelMode AppSettings::hwAccelMode() const {
    const int val = m_settings->value(QStringLiteral("engine/hwdec"), 0).toInt();
    if (val < 0 || val > static_cast<int>(engine::HwAccelMode::Nvdec)) {
        return engine::HwAccelMode::Auto;
    }
    return static_cast<engine::HwAccelMode>(val);
}

void AppSettings::setHwAccelMode(engine::HwAccelMode mode) {
    m_settings->setValue(QStringLiteral("engine/hwdec"), static_cast<int>(mode));
}

int AppSettings::ytDlpMaxHeight() const {
    return m_settings->value(QStringLiteral("network/ytdl_max_height"), 1080).toInt();
}

void AppSettings::setYtDlpMaxHeight(int maxHeight) {
    m_settings->setValue(QStringLiteral("network/ytdl_max_height"), maxHeight);
}

QString AppSettings::jellyfinServerUrl() const {
    return m_settings->value(QStringLiteral("services/jellyfin_url")).toString();
}

void AppSettings::setJellyfinServerUrl(const QString& url) {
    m_settings->setValue(QStringLiteral("services/jellyfin_url"), sanitizedServerUrl(url));
}

QString AppSettings::navidromeServerUrl() const {
    return m_settings->value(QStringLiteral("services/navidrome_url")).toString();
}

void AppSettings::setNavidromeServerUrl(const QString& url) {
    m_settings->setValue(QStringLiteral("services/navidrome_url"), sanitizedServerUrl(url));
}

bool AppSettings::resumePlaybackEnabled() const {
    return m_settings->value(QStringLiteral("playback/resume_enabled"), true).toBool();
}

void AppSettings::setResumePlaybackEnabled(bool enabled) {
    m_settings->setValue(QStringLiteral("playback/resume_enabled"), enabled);
}

bool AppSettings::gaplessPlaybackEnabled() const {
    return m_settings->value(QStringLiteral("playback/gapless_enabled"), true).toBool();
}

void AppSettings::setGaplessPlaybackEnabled(bool enabled) {
    m_settings->setValue(QStringLiteral("playback/gapless_enabled"), enabled);
}

bool AppSettings::rememberTrackPreferencesEnabled() const {
    return m_settings->value(QStringLiteral("playback/remember_track_preferences"), true).toBool();
}

void AppSettings::setRememberTrackPreferencesEnabled(bool enabled) {
    m_settings->setValue(QStringLiteral("playback/remember_track_preferences"), enabled);
}

MediaTrackPreferences AppSettings::trackPreferencesForFolder(const QString& folder) const {
    if (folder.trimmed().isEmpty()) {
        return {};
    }

    const QByteArray json =
        m_settings->value(QStringLiteral("playback/track_preferences/%1").arg(hashedKey(folder)))
            .toByteArray();
    const QJsonDocument document = QJsonDocument::fromJson(json);
    if (!document.isObject()) {
        return {};
    }

    const QJsonObject object = document.object();
    return {trackPreferenceFromJson(object.value(QStringLiteral("audio"))),
            trackPreferenceFromJson(object.value(QStringLiteral("subtitle")))};
}

void AppSettings::setTrackPreferencesForFolder(const QString& folder,
                                               const MediaTrackPreferences& preferences) {
    if (folder.trimmed().isEmpty()) {
        return;
    }

    const QString key = QStringLiteral("playback/track_preferences/%1").arg(hashedKey(folder));
    if (!preferences.audio.configured && !preferences.subtitle.configured) {
        m_settings->remove(key);
        return;
    }

    const QJsonObject object{
        {QStringLiteral("audio"), trackPreferenceToJson(preferences.audio)},
        {QStringLiteral("subtitle"), trackPreferenceToJson(preferences.subtitle)}};
    m_settings->setValue(key, QJsonDocument(object).toJson(QJsonDocument::Compact));
}

bool AppSettings::audioVisualizerEnabled() const {
    return m_settings->value(QStringLiteral("ui/audio_visualizer"), true).toBool();
}

void AppSettings::setAudioVisualizerEnabled(bool enabled) {
    m_settings->setValue(QStringLiteral("ui/audio_visualizer"), enabled);
}

bool AppSettings::playlistVisible() const {
    return m_settings->value(QStringLiteral("ui/playlist_visible"), true).toBool();
}

void AppSettings::setPlaylistVisible(bool visible) {
    m_settings->setValue(QStringLiteral("ui/playlist_visible"), visible);
}

QString AppSettings::screenshotDirectory() const {
    QString fallback = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    if (fallback.isEmpty()) {
        fallback = QDir::homePath();
    }
    return m_settings
        ->value(QStringLiteral("paths/screenshots"),
                QDir(fallback).filePath(QStringLiteral("MeMiPlayer")))
        .toString();
}

void AppSettings::setScreenshotDirectory(const QString& dir) {
    m_settings->setValue(QStringLiteral("paths/screenshots"), dir);
}

engine::VideoFilterSettings AppSettings::videoFilters() const {
    engine::VideoFilterSettings f;
    f.brightness = m_settings->value(QStringLiteral("video/brightness"), 0).toInt();
    f.contrast = m_settings->value(QStringLiteral("video/contrast"), 0).toInt();
    f.saturation = m_settings->value(QStringLiteral("video/saturation"), 0).toInt();
    f.deinterlace = m_settings->value(QStringLiteral("video/deinterlace"), false).toBool();
    f.aspectRatio = engine::aspectRatioFromString(
        m_settings->value(QStringLiteral("video/aspect_ratio"), QStringLiteral("auto")).toString());
    const int rot = m_settings->value(QStringLiteral("video/rotation_deg"), 0).toInt();
    f.rotationDeg = (rot == 90 || rot == 180 || rot == 270) ? rot : 0;
    f.zoomPercent =
        (std::clamp)(m_settings->value(QStringLiteral("video/zoom_percent"), 0).toInt(), -50, 150);
    const int tm = m_settings->value(QStringLiteral("video/tone_mapping"), 0).toInt();
    f.toneMapping = (tm >= 0 && tm <= static_cast<int>(engine::ToneMappingMode::Clip))
                        ? static_cast<engine::ToneMappingMode>(tm)
                        : engine::ToneMappingMode::Auto;
    return f;
}

void AppSettings::setVideoFilters(const engine::VideoFilterSettings& filters) {
    m_settings->setValue(QStringLiteral("video/brightness"), filters.brightness);
    m_settings->setValue(QStringLiteral("video/contrast"), filters.contrast);
    m_settings->setValue(QStringLiteral("video/saturation"), filters.saturation);
    m_settings->setValue(QStringLiteral("video/deinterlace"), filters.deinterlace);
    m_settings->setValue(QStringLiteral("video/aspect_ratio"),
                         engine::aspectRatioToString(filters.aspectRatio));
    m_settings->setValue(QStringLiteral("video/rotation_deg"), filters.rotationDeg);
    m_settings->setValue(QStringLiteral("video/zoom_percent"),
                         (std::clamp)(filters.zoomPercent, -50, 150));
    m_settings->setValue(QStringLiteral("video/tone_mapping"),
                         static_cast<int>(filters.toneMapping));
}

engine::AudioEqualizerSettings AppSettings::audioEqualizer() const {
    engine::AudioEqualizerSettings eq;
    eq.enabled = m_settings->value(QStringLiteral("audio/eq_enabled"), false).toBool();
    eq.normalize = m_settings->value(QStringLiteral("audio/normalize"), false).toBool();
    const int nm =
        m_settings->value(QStringLiteral("audio/norm_mode"), eq.normalize ? 1 : 0).toInt();
    eq.normMode = (nm >= 0 && nm <= static_cast<int>(engine::AudioNormMode::LoudnormEbuR128))
                      ? static_cast<engine::AudioNormMode>(nm)
                      : engine::AudioNormMode::Off;
    eq.normalize = (eq.normMode != engine::AudioNormMode::Off);
    const int rg = m_settings->value(QStringLiteral("audio/replaygain"), 0).toInt();
    eq.replayGain = (rg >= 0 && rg <= static_cast<int>(engine::ReplayGainMode::Album))
                        ? static_cast<engine::ReplayGainMode>(rg)
                        : engine::ReplayGainMode::Off;
    eq.compressorEnabled =
        m_settings->value(QStringLiteral("audio/compressor_enabled"), false).toBool();
    const int val = m_settings->value(QStringLiteral("audio/compressor_strength"), 50).toInt();
    eq.compressorStrength = (std::clamp)(val, 0, 100);
    for (size_t i = 0; i < eq.bandGainsDb.size(); ++i) {
        eq.bandGainsDb[i] =
            m_settings->value(QStringLiteral("audio/eq_band_%1").arg(i), 0.0).toDouble();
    }
    return eq;
}

void AppSettings::setAudioEqualizer(const engine::AudioEqualizerSettings& eq) {
    m_settings->setValue(QStringLiteral("audio/eq_enabled"), eq.enabled);
    m_settings->setValue(QStringLiteral("audio/normalize"),
                         eq.normalize || eq.normMode != engine::AudioNormMode::Off);
    m_settings->setValue(QStringLiteral("audio/norm_mode"), static_cast<int>(eq.normMode));
    m_settings->setValue(QStringLiteral("audio/replaygain"), static_cast<int>(eq.replayGain));
    m_settings->setValue(QStringLiteral("audio/compressor_enabled"), eq.compressorEnabled);
    m_settings->setValue(QStringLiteral("audio/compressor_strength"),
                         (std::clamp)(eq.compressorStrength, 0, 100));
    for (size_t i = 0; i < eq.bandGainsDb.size(); ++i) {
        m_settings->setValue(QStringLiteral("audio/eq_band_%1").arg(i), eq.bandGainsDb[i]);
    }
}

engine::SubtitleSettings AppSettings::subtitleSettings() const {
    engine::SubtitleSettings s;
    s.fontSize = m_settings->value(QStringLiteral("subtitles/font_size"), 44).toInt();
    s.color =
        m_settings->value(QStringLiteral("subtitles/color"), QStringLiteral("#FFFFFF")).toString();
    s.fontFamily =
        m_settings->value(QStringLiteral("subtitles/font_family"), QStringLiteral("Sans"))
            .toString();
    s.delaySeconds = m_settings->value(QStringLiteral("subtitles/delay"), 0.0).toDouble();
    s.visible = m_settings->value(QStringLiteral("subtitles/visible"), true).toBool();
    return s;
}

void AppSettings::setSubtitleSettings(const engine::SubtitleSettings& subs) {
    m_settings->setValue(QStringLiteral("subtitles/font_size"), subs.fontSize);
    m_settings->setValue(QStringLiteral("subtitles/color"), subs.color);
    m_settings->setValue(QStringLiteral("subtitles/font_family"), subs.fontFamily);
    m_settings->setValue(QStringLiteral("subtitles/delay"), subs.delaySeconds);
    m_settings->setValue(QStringLiteral("subtitles/visible"), subs.visible);
}

QStringList AppSettings::recentFiles() const {
    return m_settings->value(QStringLiteral("history/recent_files")).toStringList();
}

void AppSettings::addRecentFile(const QString& path) {
    if (path.trimmed().isEmpty() || app::sourceContainsCredentials(path)) {
        return;
    }
    QStringList list = recentFiles();
    list.removeAll(path);
    list.prepend(path);
    while (list.size() > kMaxRecentFiles) {
        list.removeLast();
    }
    m_settings->setValue(QStringLiteral("history/recent_files"), list);
}

void AppSettings::clearRecentFiles() {
    m_settings->remove(QStringLiteral("history/recent_files"));
}

QStringList AppSettings::libraryFolders() const {
    return m_settings->value(QStringLiteral("library/folders")).toStringList();
}

void AppSettings::setLibraryFolders(const QStringList& folders) {
    m_settings->setValue(QStringLiteral("library/folders"), folders);
}

QList<PlaybackBookmark> AppSettings::playbackBookmarks(const QString& source) const {
    const QJsonDocument document = QJsonDocument::fromJson(
        m_settings->value(QStringLiteral("bookmarks/%1").arg(hashedKey(source))).toByteArray());
    QList<PlaybackBookmark> bookmarks;
    if (!document.isArray()) {
        return bookmarks;
    }
    for (const QJsonValue& value : document.array()) {
        if (!value.isObject()) {
            continue;
        }
        const QJsonObject object = value.toObject();
        const double position = object.value(QStringLiteral("position")).toDouble(-1.0);
        const QString label = object.value(QStringLiteral("label")).toString();
        if (position >= 0.0 && !label.isEmpty()) {
            bookmarks.append({position, label});
        }
    }
    return bookmarks;
}

void AppSettings::addPlaybackBookmark(const QString& source, const PlaybackBookmark& bookmark) {
    if (source.isEmpty() || bookmark.positionSeconds < 0.0 || bookmark.label.trimmed().isEmpty()) {
        return;
    }
    QList<PlaybackBookmark> bookmarks = playbackBookmarks(source);
    bookmarks.append({bookmark.positionSeconds, bookmark.label.trimmed()});
    constexpr qsizetype kMaxBookmarksPerMedia = 100;
    while (bookmarks.size() > kMaxBookmarksPerMedia) {
        bookmarks.removeFirst();
    }
    QJsonArray array;
    for (const PlaybackBookmark& entry : bookmarks) {
        array.append(QJsonObject{{QStringLiteral("position"), entry.positionSeconds},
                                 {QStringLiteral("label"), entry.label}});
    }
    m_settings->setValue(QStringLiteral("bookmarks/%1").arg(hashedKey(source)),
                         QJsonDocument(array).toJson(QJsonDocument::Compact));
}

void AppSettings::clearPlaybackBookmarks(const QString& source) {
    m_settings->remove(QStringLiteral("bookmarks/%1").arg(hashedKey(source)));
}

QByteArray AppSettings::mainWindowGeometry() const {
    return m_settings->value(QStringLiteral("ui/window_geometry")).toByteArray();
}

void AppSettings::setMainWindowGeometry(const QByteArray& geometry) {
    m_settings->setValue(QStringLiteral("ui/window_geometry"), geometry);
}

bool AppSettings::autoUpdateCheckEnabled() const {
    return m_settings->value(QStringLiteral("updates/auto_check"), true).toBool();
}

void AppSettings::setAutoUpdateCheckEnabled(bool enabled) {
    m_settings->setValue(QStringLiteral("updates/auto_check"), enabled);
}

qint64 AppSettings::lastUpdateCheckUnix() const {
    return m_settings->value(QStringLiteral("updates/last_checked_unix"), 0).toLongLong();
}

void AppSettings::setLastUpdateCheckUnix(qint64 timestamp) {
    m_settings->setValue(QStringLiteral("updates/last_checked_unix"), timestamp);
}

QString AppSettings::skippedUpdateVersion() const {
    return m_settings->value(QStringLiteral("updates/skipped_version")).toString();
}

void AppSettings::setSkippedUpdateVersion(const QString& version) {
    m_settings->setValue(QStringLiteral("updates/skipped_version"), version);
}

QString AppSettings::cachedUpdateJson() const {
    return m_settings->value(QStringLiteral("updates/cached_result")).toString();
}

void AppSettings::setCachedUpdateJson(const QString& json) {
    m_settings->setValue(QStringLiteral("updates/cached_result"), json);
}

void AppSettings::sync() {
    m_settings->sync();
}

} // namespace memi::settings
