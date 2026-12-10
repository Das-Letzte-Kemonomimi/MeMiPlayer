#include "settings/AppUpdater.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkRequest>
#include <QProcess>
#include <QRegularExpression>
#include <QUrl>

#include <algorithm>
#include <array>

#ifndef MEMIPLAYER_BUILD_COMMIT
#define MEMIPLAYER_BUILD_COMMIT "unknown"
#endif

#ifndef MEMIPLAYER_BUILD_CHANNEL
#define MEMIPLAYER_BUILD_CHANNEL "stable"
#endif

namespace memi::settings {

namespace {

bool isHexSha256(const QString& s) {
    if (s.size() != 64) {
        return false;
    }
    for (const QChar c : s) {
        const char ch = c.toLatin1();
        const bool isHex =
            (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f') || (ch >= 'A' && ch <= 'F');
        if (!isHex) {
            return false;
        }
    }
    return true;
}

QNetworkRequest makeGithubRequest(const QUrl& url, int timeoutMs) {
    QNetworkRequest req(url);
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                     QNetworkRequest::NoLessSafeRedirectPolicy);
    req.setTransferTimeout(timeoutMs);
    req.setRawHeader("User-Agent", QByteArray("MeMiPlayer/") + QByteArray(MEMIPLAYER_VERSION_STR));
    req.setRawHeader("Accept", "application/vnd.github+json");
    return req;
}

QString serializeUpdateInfo(const UpdateInfo& info) {
    QJsonObject obj;
    obj[QStringLiteral("available")] = info.available;
    obj[QStringLiteral("canSelfInstall")] = info.canSelfInstall;
    obj[QStringLiteral("channel")] =
        (info.channel == UpdateChannel::Dev) ? QStringLiteral("dev") : QStringLiteral("stable");
    obj[QStringLiteral("installKind")] = static_cast<int>(info.installKind);
    obj[QStringLiteral("currentVersion")] = info.currentVersion;
    obj[QStringLiteral("currentCommit")] = info.currentCommit;
    obj[QStringLiteral("latestVersion")] = info.latestVersion;
    obj[QStringLiteral("latestCommit")] = info.latestCommit;
    obj[QStringLiteral("releaseNotes")] = info.releaseNotes;
    obj[QStringLiteral("releaseUrl")] = info.releaseUrl;
    obj[QStringLiteral("assetName")] = info.assetName;
    obj[QStringLiteral("assetUrl")] = info.assetUrl;
    obj[QStringLiteral("assetSize")] = info.assetSize;
    obj[QStringLiteral("expectedSha256")] = info.expectedSha256;
    obj[QStringLiteral("checksumsUrl")] = info.checksumsUrl;
    obj[QStringLiteral("checkedAtUnix")] = info.checkedAtUnix;
    return QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Compact));
}

std::optional<UpdateInfo> deserializeUpdateInfo(const QString& raw) {
    if (raw.trimmed().isEmpty()) {
        return std::nullopt;
    }
    const QJsonDocument doc = QJsonDocument::fromJson(raw.toUtf8());
    if (!doc.isObject()) {
        return std::nullopt;
    }
    const QJsonObject obj = doc.object();
    UpdateInfo info;
    info.available = obj.value(QStringLiteral("available")).toBool();
    info.canSelfInstall = obj.value(QStringLiteral("canSelfInstall")).toBool();
    info.channel = (obj.value(QStringLiteral("channel")).toString() == QStringLiteral("dev"))
                       ? UpdateChannel::Dev
                       : UpdateChannel::Stable;
    info.installKind = static_cast<InstallKind>(obj.value(QStringLiteral("installKind")).toInt());
    info.currentVersion = obj.value(QStringLiteral("currentVersion")).toString();
    info.currentCommit = obj.value(QStringLiteral("currentCommit")).toString();
    info.latestVersion = obj.value(QStringLiteral("latestVersion")).toString();
    info.latestCommit = obj.value(QStringLiteral("latestCommit")).toString();
    info.releaseNotes = obj.value(QStringLiteral("releaseNotes")).toString();
    info.releaseUrl = obj.value(QStringLiteral("releaseUrl")).toString();
    info.assetName = obj.value(QStringLiteral("assetName")).toString();
    info.assetUrl = obj.value(QStringLiteral("assetUrl")).toString();
    info.assetSize = obj.value(QStringLiteral("assetSize")).toInteger();
    info.expectedSha256 = obj.value(QStringLiteral("expectedSha256")).toString();
    info.checksumsUrl = obj.value(QStringLiteral("checksumsUrl")).toString();
    info.checkedAtUnix = obj.value(QStringLiteral("checkedAtUnix")).toInteger();
    return info;
}

} // namespace

AppUpdater::AppUpdater(AppSettings* settings, QObject* parent)
    : QObject(parent), m_settings(settings) {
    if (m_settings) {
        m_latestInfo = loadCachedInfo(currentBuildInfo());
    }
    m_backgroundTimer.setInterval(kAutoCheckIntervalSecs * 1000);
    connect(&m_backgroundTimer, &QTimer::timeout, this, [this]() {
        if (m_settings && m_settings->autoUpdateCheckEnabled()) {
            checkForUpdates(false);
        }
    });
    m_backgroundTimer.start();
}

AppUpdater::~AppUpdater() {
    if (m_activeReply) {
        m_activeReply->abort();
    }
}

BuildInfo AppUpdater::buildInfo() const {
    return currentBuildInfo();
}

std::optional<UpdateInfo> AppUpdater::latestInfo() const {
    return m_latestInfo;
}

bool AppUpdater::hasActionableUpdate() const {
    if (m_installedReady) {
        return true;
    }
    if (!m_latestInfo || !m_latestInfo->available) {
        return false;
    }
    if (m_settings) {
        const QString skipped = m_settings->skippedUpdateVersion();
        if (!skipped.isEmpty() && skipped == m_latestInfo->latestVersion) {
            return false;
        }
    }
    return true;
}

BuildInfo AppUpdater::currentBuildInfo() {
    BuildInfo b;
    b.version = QStringLiteral(MEMIPLAYER_VERSION_STR);
    b.commit = QStringLiteral(MEMIPLAYER_BUILD_COMMIT);
    b.commitShort = (b.commit.size() >= 7 && b.commit != QStringLiteral("unknown"))
                        ? b.commit.left(7)
                        : b.commit;

    const QString envChannel = qEnvironmentVariable("MEMIPLAYER_CHANNEL");
    b.channel = effectiveChannel(envChannel, QStringLiteral(MEMIPLAYER_BUILD_CHANNEL));

    const QString appimage = qEnvironmentVariable("APPIMAGE");
    const QString home = QDir::homePath();
    bool writable = false;
    if (!appimage.isEmpty()) {
        const QFileInfo fi(appimage);
        const QFileInfo dirFi(fi.absolutePath());
        writable = fi.exists() && fi.isWritable() && dirFi.isWritable();
    }
    const bool isDevRun = b.version.endsWith(QStringLiteral("-dev"));
    b.installKind = classifyInstall(appimage, home, writable, isDevRun);
    return b;
}

InstallKind AppUpdater::classifyInstall(const QString& appimagePath, const QString& homeDir,
                                        bool writable, bool isDevRun) {
    if (appimagePath.trimmed().isEmpty()) {
        return isDevRun ? InstallKind::DevRun : InstallKind::System;
    }
    const QString parent = QDir::cleanPath(QFileInfo(appimagePath).absolutePath());
    const QString managedStable =
        QDir::cleanPath(homeDir + QStringLiteral("/.local/share/memiplayer"));
    const QString managedDev =
        QDir::cleanPath(homeDir + QStringLiteral("/.local/share/memiplayer-dev"));
    if (writable && (parent == managedStable || parent == managedDev)) {
        return InstallKind::AppImageManaged;
    }
    return InstallKind::AppImageOther;
}

UpdateChannel AppUpdater::effectiveChannel(const QString& channelEnv, const QString& buildChannel) {
    const QString envLow = channelEnv.trimmed().toLower();
    const QString bldLow = buildChannel.trimmed().toLower();
    if (envLow == QStringLiteral("dev") || bldLow == QStringLiteral("dev")) {
        return UpdateChannel::Dev;
    }
    return UpdateChannel::Stable;
}

bool AppUpdater::canSelfInstall(InstallKind kind, UpdateChannel channel) noexcept {
    return kind == InstallKind::AppImageManaged ||
           (kind == InstallKind::DevRun && channel == UpdateChannel::Dev);
}

QString AppUpdater::installTargetPath(InstallKind kind, UpdateChannel channel,
                                      const QString& appimagePath, const QString& homeDir) {
    if (kind == InstallKind::AppImageManaged && !appimagePath.isEmpty()) {
        return appimagePath;
    }
    if (kind == InstallKind::DevRun && channel == UpdateChannel::Dev && !homeDir.isEmpty()) {
        return QDir::cleanPath(
            homeDir + QStringLiteral("/.local/share/memiplayer-dev/memiplayer-dev.AppImage"));
    }
    return {};
}

QString AppUpdater::restartTargetPath(const QString& homeDir, UpdateChannel channel,
                                      const QString& appimagePath) {
    if (!homeDir.isEmpty()) {
        const QString launcher =
            QDir::cleanPath(homeDir + QStringLiteral("/.local/bin/") +
                            (channel == UpdateChannel::Dev ? QStringLiteral("memiplayer-dev")
                                                           : QStringLiteral("memiplayer")));
        if (QFileInfo::exists(launcher)) {
            return launcher;
        }
    }
    if (!appimagePath.isEmpty() && QFileInfo::exists(appimagePath)) {
        return appimagePath;
    }
    return {};
}

QString AppUpdater::stagingPath(const QString& targetPath) {
    return targetPath + QStringLiteral(".update");
}

bool AppUpdater::validateGithubHttpsUrl(const QString& url) {
    const QUrl parsed(url);
    if (!parsed.isValid() ||
        parsed.scheme().compare(QStringLiteral("https"), Qt::CaseInsensitive) != 0) {
        return false;
    }
    const QString host = parsed.host().toLower();
    return host == QStringLiteral("github.com") || host.endsWith(QStringLiteral(".github.com")) ||
           host == QStringLiteral("githubusercontent.com") ||
           host.endsWith(QStringLiteral(".githubusercontent.com"));
}

QString AppUpdater::digestSha256(const QString& digestField) {
    const QString trimmed = digestField.trimmed();
    if (!trimmed.startsWith(QStringLiteral("sha256:"), Qt::CaseInsensitive)) {
        return {};
    }
    const QString hex = trimmed.mid(7).toLower();
    return isHexSha256(hex) ? hex : QString();
}

QString AppUpdater::parseSha256Sums(const QString& sumsText, const QString& fileName) {
    const QStringList lines = sumsText.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const QString& rawLine : lines) {
        const QString line = rawLine.trimmed();
        const int ws = line.indexOf(QRegularExpression(QStringLiteral("\\s+")));
        if (ws <= 0) {
            continue;
        }
        const QString hash = line.left(ws).toLower();
        QString name = line.mid(ws).trimmed();
        if (name.startsWith(QLatin1Char('*'))) {
            name = name.mid(1);
        }
        if (name == fileName && isHexSha256(hash)) {
            return hash;
        }
    }
    return {};
}

bool AppUpdater::verifyPayloadSha256(const QByteArray& payload, const QString& expectedSha256) {
    const QString expected = expectedSha256.trimmed().toLower();
    if (payload.isEmpty() || !isHexSha256(expected)) {
        return false;
    }
    const QString actual =
        QString::fromLatin1(QCryptographicHash::hash(payload, QCryptographicHash::Sha256).toHex())
            .toLower();
    return actual == expected;
}

QString AppUpdater::extractCommitFromNotes(const QString& notes) {
    static const QRegularExpression re(QStringLiteral("([0-9a-fA-F]{7,40})"));
    for (const QString& line : notes.split(QLatin1Char('\n'))) {
        if (line.contains(QStringLiteral("Commit"), Qt::CaseInsensitive)) {
            const auto match = re.match(line);
            if (match.hasMatch()) {
                return match.captured(1).toLower();
            }
        }
    }
    return {};
}

bool AppUpdater::commitsMatch(const QString& a, const QString& b) {
    const QString lhs = a.trimmed().toLower();
    const QString rhs = b.trimmed().toLower();
    if (lhs.size() < 7 || rhs.size() < 7 || lhs == QStringLiteral("unknown") ||
        rhs == QStringLiteral("unknown")) {
        return false;
    }
    return lhs.startsWith(rhs) || rhs.startsWith(lhs);
}

int AppUpdater::compareSemver(const QString& a, const QString& b) {
    auto normalize = [](QString v) {
        v = v.trimmed();
        if (v.startsWith(QLatin1Char('v'), Qt::CaseInsensitive)) {
            v = v.mid(1);
        }
        const int dash = v.indexOf(QLatin1Char('-'));
        if (dash >= 0) {
            v = v.left(dash);
        }
        const QStringList parts = v.split(QLatin1Char('.'));
        std::array<int, 3> nums{0, 0, 0};
        for (qsizetype i = 0; i < parts.size() && i < 3; ++i) {
            nums[static_cast<size_t>(i)] = parts.at(i).toInt();
        }
        return nums;
    };

    const auto lhs = normalize(a);
    const auto rhs = normalize(b);
    for (size_t i = 0; i < 3; ++i) {
        if (lhs[i] != rhs[i]) {
            return (lhs[i] < rhs[i]) ? -1 : 1;
        }
    }
    return 0;
}

QJsonObject AppUpdater::selectAppImageAsset(const QJsonArray& assets) {
    QJsonObject fallback;
    for (const QJsonValue& val : assets) {
        if (!val.isObject()) {
            continue;
        }
        const QJsonObject asset = val.toObject();
        const QString nameLower = asset.value(QStringLiteral("name")).toString().toLower();
        if (!nameLower.endsWith(QStringLiteral(".appimage"))) {
            continue;
        }
        if (nameLower.startsWith(QStringLiteral("linuxdeploy")) ||
            nameLower.contains(QStringLiteral("appimagetool"))) {
            continue;
        }
        if (nameLower.contains(QStringLiteral("memiplayer"))) {
            return asset;
        }
        if (fallback.isEmpty()) {
            fallback = asset;
        }
    }
    return fallback;
}

bool AppUpdater::looksLikeElfAppImage(const QString& filePath) {
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly)) {
        return false;
    }
    const QByteArray magic = f.read(4);
    return magic.size() == 4 && magic.at(0) == '\x7f' && magic.at(1) == 'E' && magic.at(2) == 'L' &&
           magic.at(3) == 'F';
}

QList<ChangelogEntryView> AppUpdater::loadChangelog(const QString& resourceOrFilePath,
                                                    bool includeDev, AppLanguage lang) {
    QList<ChangelogEntryView> out;
    QFile f(resourceOrFilePath);
    if (!f.open(QIODevice::ReadOnly)) {
        return out;
    }
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    if (!doc.isArray()) {
        return out;
    }
    const QString langKey =
        (lang == AppLanguage::Polish) ? QStringLiteral("pl") : QStringLiteral("en");
    for (const QJsonValue& v : doc.array()) {
        if (!v.isObject()) {
            continue;
        }
        const QJsonObject obj = v.toObject();
        const bool isDev = obj.value(QStringLiteral("isDev")).toBool();
        if (isDev && !includeDev) {
            continue;
        }
        ChangelogEntryView entry;
        entry.version = obj.value(QStringLiteral("version")).toString();
        entry.codename = obj.value(QStringLiteral("codename")).toString();
        entry.date = obj.value(QStringLiteral("date")).toString();
        entry.author = obj.value(QStringLiteral("author")).toString();
        entry.isDev = isDev;

        auto readList = [&langKey](const QJsonArray& arr) {
            QStringList items;
            for (const QJsonValue& iv : arr) {
                if (iv.isObject()) {
                    const QJsonObject io = iv.toObject();
                    QString txt = io.value(langKey).toString();
                    if (txt.isEmpty()) {
                        txt = io.value(QStringLiteral("en")).toString();
                    }
                    if (!txt.isEmpty()) {
                        items.append(txt);
                    }
                }
            }
            return items;
        };

        entry.added = readList(obj.value(QStringLiteral("added")).toArray());
        entry.changed = readList(obj.value(QStringLiteral("changed")).toArray());
        entry.fixed = readList(obj.value(QStringLiteral("fixed")).toArray());
        out.append(entry);
    }
    return out;
}

void AppUpdater::checkForUpdates(bool force) {
    if (m_checking || m_installing) {
        return;
    }
    const BuildInfo build = currentBuildInfo();
    const qint64 nowUnix = QDateTime::currentSecsSinceEpoch();
    if (!force && m_settings) {
        const qint64 last = m_settings->lastUpdateCheckUnix();
        if (last > 0 && (nowUnix - last) < kAutoCheckIntervalSecs) {
            if (const auto cached = loadCachedInfo(build)) {
                m_latestInfo = cached;
                emit checkFinished(*cached);
                emit stateChanged();
                return;
            }
        }
    }
    fetchRelease(force);
}

void AppUpdater::fetchRelease(bool /*force*/) {
    m_checking = true;
    emit checkStarted();
    emit stateChanged();

    const BuildInfo build = currentBuildInfo();
    const QString endpoint =
        (build.channel == UpdateChannel::Dev)
            ? QStringLiteral("%1/releases/tags/dev-build").arg(QString::fromLatin1(kGithubApiBase))
            : QStringLiteral("%1/releases/latest").arg(QString::fromLatin1(kGithubApiBase));

    QNetworkReply* reply = m_nam.get(makeGithubRequest(QUrl(endpoint), 20000));
    m_activeReply = reply;
    connect(reply, &QNetworkReply::finished, this, [this, reply, build]() {
        m_checking = false;
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            const int httpStatus =
                reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            if (build.channel == UpdateChannel::Dev && httpStatus == 404) {
                UpdateInfo empty;
                empty.available = false;
                empty.channel = build.channel;
                empty.installKind = build.installKind;
                empty.currentVersion = build.version;
                empty.currentCommit = build.commit;
                empty.checkedAtUnix = QDateTime::currentSecsSinceEpoch();
                m_latestInfo = empty;
                saveCachedInfo(empty);
                emit checkFinished(empty);
                emit stateChanged();
                return;
            }
            emit checkFailed(reply->errorString());
            emit stateChanged();
            return;
        }

        const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        if (!doc.isObject()) {
            emit checkFailed(QStringLiteral("Invalid GitHub Releases JSON payload."));
            emit stateChanged();
            return;
        }

        const QJsonObject rel = doc.object();
        const QString tag = rel.value(QStringLiteral("tag_name")).toString();
        const QString body = rel.value(QStringLiteral("body")).toString();
        const QJsonArray assets = rel.value(QStringLiteral("assets")).toArray();

        UpdateInfo info;
        info.channel = build.channel;
        info.installKind = build.installKind;
        info.currentVersion = build.version;
        info.currentCommit = build.commit;
        info.releaseUrl = rel.value(QStringLiteral("html_url")).toString();
        info.releaseNotes = body.trimmed().left(4000);
        info.checkedAtUnix = QDateTime::currentSecsSinceEpoch();

        if (build.channel == UpdateChannel::Dev) {
            QString remoteCommit = extractCommitFromNotes(body);
            if (remoteCommit.isEmpty()) {
                remoteCommit = rel.value(QStringLiteral("target_commitish")).toString().toLower();
            }
            info.latestCommit = remoteCommit;
            info.latestVersion = remoteCommit.isEmpty()
                                     ? QStringLiteral("dev-build")
                                     : QStringLiteral("dev-%1").arg(remoteCommit.left(7));
            info.available = !remoteCommit.isEmpty() && !commitsMatch(build.commit, remoteCommit);
        } else {
            const QString ver =
                tag.startsWith(QLatin1Char('v'), Qt::CaseInsensitive) ? tag.mid(1) : tag;
            info.latestVersion = ver;
            info.available = compareSemver(build.version, ver) < 0;
        }

        const QJsonObject appAsset = selectAppImageAsset(assets);
        if (!appAsset.isEmpty()) {
            info.assetName = appAsset.value(QStringLiteral("name")).toString();
            info.assetUrl = appAsset.value(QStringLiteral("browser_download_url")).toString();
            info.assetSize = appAsset.value(QStringLiteral("size")).toInteger();
            info.expectedSha256 = digestSha256(appAsset.value(QStringLiteral("digest")).toString());
        }
        for (const QJsonValue& v : assets) {
            const QJsonObject ao = v.toObject();
            if (ao.value(QStringLiteral("name")).toString() == QStringLiteral("SHA256SUMS")) {
                info.checksumsUrl = ao.value(QStringLiteral("browser_download_url")).toString();
                break;
            }
        }

        const bool hasChecksumSource =
            !info.expectedSha256.isEmpty() || validateGithubHttpsUrl(info.checksumsUrl);
        info.canSelfInstall = info.available && canSelfInstall(build.installKind, build.channel) &&
                              validateGithubHttpsUrl(info.assetUrl) && hasChecksumSource;

        m_latestInfo = info;
        saveCachedInfo(info);
        emit checkFinished(info);
        emit stateChanged();
    });
}

void AppUpdater::installUpdate() {
    if (m_installing || !m_latestInfo || !m_latestInfo->available) {
        return;
    }
    const BuildInfo build = currentBuildInfo();
    if (!canSelfInstall(build.installKind, build.channel)) {
        emit installFinished(
            false, QStringLiteral("Self-update only supports managed AppImage installs."));
        return;
    }
    const QString targetPath = installTargetPath(
        build.installKind, build.channel, qEnvironmentVariable("APPIMAGE"), QDir::homePath());
    if (targetPath.isEmpty() || !validateGithubHttpsUrl(m_latestInfo->assetUrl)) {
        emit installFinished(false,
                             QStringLiteral("Could not determine AppImage target or asset URL."));
        return;
    }

    m_installing = true;
    emit installStarted();
    emit stateChanged();

    resolveChecksumsAndDownload(*m_latestInfo, targetPath);
}

void AppUpdater::resolveChecksumsAndDownload(const UpdateInfo& info, const QString& targetPath) {
    if (!info.expectedSha256.isEmpty()) {
        downloadAssetToStaging(info, info.expectedSha256, targetPath);
        return;
    }
    if (!validateGithubHttpsUrl(info.checksumsUrl)) {
        m_installing = false;
        emit installFinished(
            false, QStringLiteral("Missing verified SHA-256 checksum source for this release."));
        emit stateChanged();
        return;
    }

    QNetworkReply* reply = m_nam.get(makeGithubRequest(QUrl(info.checksumsUrl), 25000));
    m_activeReply = reply;
    connect(reply, &QNetworkReply::finished, this, [this, reply, info, targetPath]() {
        reply->deleteLater();
        QString sha;
        if (reply->error() == QNetworkReply::NoError) {
            sha = parseSha256Sums(QString::fromUtf8(reply->readAll()), info.assetName);
        }
        if (sha.isEmpty()) {
            m_installing = false;
            emit installFinished(
                false, QStringLiteral("Could not resolve SHA-256 checksum from SHA256SUMS."));
            emit stateChanged();
            return;
        }
        downloadAssetToStaging(info, sha, targetPath);
    });
}

void AppUpdater::downloadAssetToStaging(const UpdateInfo& info, const QString& expectedSha256,
                                        const QString& targetPath) {
    if (!isHexSha256(expectedSha256.trimmed().toLower())) {
        m_installing = false;
        emit installFinished(false, QStringLiteral("Refusing unverified update without SHA-256."));
        emit stateChanged();
        return;
    }
    QDir().mkpath(QFileInfo(targetPath).absolutePath());
    const QString tmpPath = stagingPath(targetPath);
    QFile::remove(tmpPath);

    QNetworkReply* reply = m_nam.get(makeGithubRequest(QUrl(info.assetUrl), 300000));
    m_activeReply = reply;

    connect(reply, &QNetworkReply::downloadProgress, this, [this](qint64 rec, qint64 tot) {
        if (tot > 0) {
            const int pct = static_cast<int>(std::clamp<qint64>((rec * 100) / tot, 0, 100));
            emit installProgress(pct);
        }
    });

    connect(
        reply, &QNetworkReply::finished, this,
        [this, reply, expectedSha256, targetPath, tmpPath]() {
            m_installing = false;
            reply->deleteLater();

            if (reply->error() != QNetworkReply::NoError) {
                QFile::remove(tmpPath);
                emit installFinished(false, reply->errorString());
                emit stateChanged();
                return;
            }

            const QByteArray payload = reply->readAll();
            if (payload.isEmpty()) {
                QFile::remove(tmpPath);
                emit installFinished(false, QStringLiteral("Downloaded update file is empty."));
                emit stateChanged();
                return;
            }

            if (!verifyPayloadSha256(payload, expectedSha256)) {
                QFile::remove(tmpPath);
                emit installFinished(false, QStringLiteral("SHA-256 verification failed."));
                emit stateChanged();
                return;
            }

            {
                QFile out(tmpPath);
                if (!out.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                    emit installFinished(false, QStringLiteral("Failed to write staging file."));
                    emit stateChanged();
                    return;
                }
                if (out.write(payload) != payload.size()) {
                    out.close();
                    QFile::remove(tmpPath);
                    emit installFinished(false,
                                         QStringLiteral("Incomplete write to staging file."));
                    emit stateChanged();
                    return;
                }
            }

            if (!looksLikeElfAppImage(tmpPath)) {
                QFile::remove(tmpPath);
                emit installFinished(false, QStringLiteral("Downloaded file is not an AppImage."));
                emit stateChanged();
                return;
            }

            QFile::setPermissions(tmpPath, QFileDevice::ReadOwner | QFileDevice::WriteOwner |
                                               QFileDevice::ExeOwner | QFileDevice::ReadGroup |
                                               QFileDevice::ExeGroup | QFileDevice::ReadOther |
                                               QFileDevice::ExeOther);

            QFile::remove(targetPath);
            if (!QFile::rename(tmpPath, targetPath)) {
                QFile::remove(tmpPath);
                emit installFinished(false, QStringLiteral("Failed to replace AppImage."));
                emit stateChanged();
                return;
            }

            m_installedReady = true;
            emit installProgress(100);
            emit installFinished(true, targetPath);
            emit stateChanged();
        });
}

bool AppUpdater::restartAfterUpdate() {
    const BuildInfo build = currentBuildInfo();
    const QString target =
        restartTargetPath(QDir::homePath(), build.channel, qEnvironmentVariable("APPIMAGE"));
    if (target.isEmpty()) {
        return false;
    }

    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("MEMIPLAYER_CHANNEL"), build.channel == UpdateChannel::Dev
                                                         ? QStringLiteral("dev")
                                                         : QStringLiteral("stable"));

    QProcess proc;
    proc.setProgram(QStringLiteral("sh"));
    proc.setArguments({QStringLiteral("-c"), QStringLiteral("sleep 1; exec \"$0\""), target});
    proc.setProcessEnvironment(env);
    if (!proc.startDetached()) {
        return false;
    }
    QCoreApplication::quit();
    return true;
}

void AppUpdater::skipCurrentUpdate() {
    if (m_settings && m_latestInfo && !m_latestInfo->latestVersion.isEmpty()) {
        m_settings->setSkippedUpdateVersion(m_latestInfo->latestVersion);
        m_settings->sync();
        emit stateChanged();
    }
}

void AppUpdater::saveCachedInfo(const UpdateInfo& info) {
    if (!m_settings) {
        return;
    }
    m_settings->setLastUpdateCheckUnix(info.checkedAtUnix);
    m_settings->setCachedUpdateJson(serializeUpdateInfo(info));
    m_settings->sync();
}

std::optional<UpdateInfo> AppUpdater::loadCachedInfo(const BuildInfo& build) const {
    if (!m_settings) {
        return std::nullopt;
    }
    const auto info = deserializeUpdateInfo(m_settings->cachedUpdateJson());
    if (!info) {
        return std::nullopt;
    }
    if (info->currentVersion != build.version || info->currentCommit != build.commit ||
        info->installKind != build.installKind || info->channel != build.channel) {
        return std::nullopt;
    }
    return info;
}

} // namespace memi::settings
