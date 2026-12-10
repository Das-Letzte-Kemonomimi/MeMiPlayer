#pragma once

#include "settings/AppSettings.h"

#include <QJsonArray>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QTimer>

#include <cstdint>
#include <optional>

namespace memi::settings {

enum class UpdateChannel : uint8_t {
    Stable = 0,
    Dev,
};

enum class InstallKind : uint8_t {
    AppImageManaged = 0,
    AppImageOther,
    System,
    DevRun,
};

struct BuildInfo {
    QString version;
    QString commit;
    QString commitShort;
    UpdateChannel channel = UpdateChannel::Stable;
    InstallKind installKind = InstallKind::System;
};

struct UpdateInfo {
    bool available = false;
    bool canSelfInstall = false;
    UpdateChannel channel = UpdateChannel::Stable;
    InstallKind installKind = InstallKind::System;
    QString currentVersion;
    QString currentCommit;
    QString latestVersion;
    QString latestCommit;
    QString releaseNotes;
    QString releaseUrl;
    QString assetName;
    QString assetUrl;
    qint64 assetSize = 0;
    QString expectedSha256;
    QString checksumsUrl;
    qint64 checkedAtUnix = 0;
};

struct ChangelogEntryView {
    QString version;
    QString codename;
    QString date;
    QString author;
    bool isDev = false;
    QStringList added;
    QStringList changed;
    QStringList fixed;
};

/**
 * @brief Checks GitHub Releases for Stable and Dev updates and safely self-updates managed
 * AppImage installs (with SHA-256 + ELF verification).
 */
class AppUpdater final : public QObject {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(AppUpdater)

  public:
    static constexpr const char* kGithubApiBase =
        "https://api.github.com/repos/Das-Letzte-Kemonomimi/MeMiPlayer";
    static constexpr qint64 kAutoCheckIntervalSecs = 6 * 60 * 60;

    explicit AppUpdater(AppSettings* settings, QObject* parent = nullptr);
    ~AppUpdater() override;

    [[nodiscard]] BuildInfo buildInfo() const;
    [[nodiscard]] std::optional<UpdateInfo> latestInfo() const;
    [[nodiscard]] bool isChecking() const noexcept { return m_checking; }
    [[nodiscard]] bool isInstalling() const noexcept { return m_installing; }
    [[nodiscard]] bool isInstalledReady() const noexcept { return m_installedReady; }
    [[nodiscard]] bool hasActionableUpdate() const;

    void checkForUpdates(bool force = false);
    void installUpdate();
    bool restartAfterUpdate();
    void skipCurrentUpdate();

    // Pure testable helpers
    [[nodiscard]] static BuildInfo currentBuildInfo();
    [[nodiscard]] static InstallKind classifyInstall(const QString& appimagePath,
                                                     const QString& homeDir, bool writable,
                                                     bool isDevRun);
    [[nodiscard]] static UpdateChannel effectiveChannel(const QString& channelEnv,
                                                        const QString& buildChannel);
    [[nodiscard]] static bool canSelfInstall(InstallKind kind, UpdateChannel channel) noexcept;
    [[nodiscard]] static QString installTargetPath(InstallKind kind, UpdateChannel channel,
                                                   const QString& appimagePath,
                                                   const QString& homeDir);
    [[nodiscard]] static QString restartTargetPath(const QString& homeDir, UpdateChannel channel,
                                                   const QString& appimagePath);
    [[nodiscard]] static QString stagingPath(const QString& targetPath);
    [[nodiscard]] static bool validateGithubHttpsUrl(const QString& url);
    [[nodiscard]] static QString digestSha256(const QString& digestField);
    [[nodiscard]] static QString parseSha256Sums(const QString& sumsText, const QString& fileName);
    [[nodiscard]] static bool verifyPayloadSha256(const QByteArray& payload,
                                                  const QString& expectedSha256);
    [[nodiscard]] static QString extractCommitFromNotes(const QString& notes);
    [[nodiscard]] static bool commitsMatch(const QString& a, const QString& b);
    [[nodiscard]] static int compareSemver(const QString& a, const QString& b);
    [[nodiscard]] static QJsonObject selectAppImageAsset(const QJsonArray& assets);
    [[nodiscard]] static bool looksLikeElfAppImage(const QString& filePath);
    [[nodiscard]] static QList<ChangelogEntryView> loadChangelog(const QString& resourceOrFilePath,
                                                                 bool includeDev, AppLanguage lang);

  signals:
    void checkStarted();
    void checkFinished(const memi::settings::UpdateInfo& info);
    void checkFailed(const QString& errorMessage);
    void installStarted();
    void installProgress(int percent);
    void installFinished(bool ok, const QString& message);
    void stateChanged();

  private:
    void fetchRelease(bool force);
    void resolveChecksumsAndDownload(const UpdateInfo& info, const QString& targetPath);
    void downloadAssetToStaging(const UpdateInfo& info, const QString& expectedSha256,
                                const QString& targetPath);
    void saveCachedInfo(const UpdateInfo& info);
    [[nodiscard]] std::optional<UpdateInfo> loadCachedInfo(const BuildInfo& build) const;

    AppSettings* m_settings = nullptr;
    QNetworkAccessManager m_nam;
    QPointer<QNetworkReply> m_activeReply;
    std::optional<UpdateInfo> m_latestInfo;
    bool m_checking = false;
    bool m_installing = false;
    bool m_installedReady = false;
    QTimer m_backgroundTimer;
};

} // namespace memi::settings
