#include "settings/ResumeHistoryStore.h"

#include "app/SourcePrivacy.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>

#include <algorithm>
#include <vector>

namespace memi::settings {

namespace {
constexpr int kMaxEntries = 500;
} // namespace

ResumeHistoryStore::ResumeHistoryStore(QString storageFilePath)
    : m_storagePath(storageFilePath.isEmpty() ? defaultStoragePath() : std::move(storageFilePath)) {
    load();
}

QString ResumeHistoryStore::defaultStoragePath() {
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (dir.isEmpty()) {
        dir = QDir::homePath() + QStringLiteral("/.memiplayer");
    }
    return QDir(dir).filePath(QStringLiteral("resume_history.json"));
}

bool ResumeHistoryStore::isResumablePosition(double positionSeconds, double durationSeconds) {
    if (positionSeconds < 5.0) {
        return false;
    }
    if (durationSeconds > 10.0 && positionSeconds >= durationSeconds * 0.95) {
        return false;
    }
    return true;
}

void ResumeHistoryStore::load() {
    m_entries.clear();
    QFile f(m_storagePath);
    if (!f.exists() || !f.open(QIODevice::ReadOnly)) {
        return;
    }
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    if (!doc.isObject()) {
        return;
    }
    const QJsonObject root = doc.object();
    for (auto it = root.constBegin(); it != root.constEnd(); ++it) {
        if (!it.value().isObject()) {
            continue;
        }
        const QJsonObject obj = it.value().toObject();
        ResumeEntry entry;
        entry.positionSeconds = obj.value(QStringLiteral("pos")).toDouble(0.0);
        entry.durationSeconds = obj.value(QStringLiteral("dur")).toDouble(0.0);
        entry.updatedEpochSec = obj.value(QStringLiteral("ts")).toInteger(0);
        m_entries.insert(it.key(), entry);
    }
}

bool ResumeHistoryStore::save() const {
    QDir().mkpath(QFileInfo(m_storagePath).absolutePath());
    QJsonObject root;
    for (auto it = m_entries.cbegin(); it != m_entries.cend(); ++it) {
        QJsonObject obj;
        obj.insert(QStringLiteral("pos"), it.value().positionSeconds);
        obj.insert(QStringLiteral("dur"), it.value().durationSeconds);
        obj.insert(QStringLiteral("ts"), it.value().updatedEpochSec);
        root.insert(it.key(), obj);
    }
    QFile f(m_storagePath);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }
    const QByteArray payload = QJsonDocument(root).toJson(QJsonDocument::Compact);
    return f.write(payload) == payload.size();
}

void ResumeHistoryStore::recordPosition(const QString& source, double positionSeconds,
                                        double durationSeconds) {
    if (source.trimmed().isEmpty()) {
        return;
    }
    if (app::sourceContainsCredentials(source)) {
        m_entries.remove(source);
        return;
    }

    if (!isResumablePosition(positionSeconds, durationSeconds)) {
        // If playback finished (>95%) remove stale saved position so replay starts at 0:00
        if (durationSeconds > 10.0 && positionSeconds >= durationSeconds * 0.95) {
            m_entries.remove(source);
        }
        return;
    }

    ResumeEntry entry;
    entry.positionSeconds = positionSeconds;
    entry.durationSeconds = durationSeconds;
    entry.updatedEpochSec = QDateTime::currentSecsSinceEpoch();
    m_entries.insert(source, entry);

    if (m_entries.size() > kMaxEntries) {
        std::vector<std::pair<qint64, QString>> byAge;
        byAge.reserve(static_cast<size_t>(m_entries.size()));
        for (auto it = m_entries.cbegin(); it != m_entries.cend(); ++it) {
            byAge.emplace_back(it.value().updatedEpochSec, it.key());
        }
        std::sort(byAge.begin(), byAge.end());
        const size_t toRemove = byAge.size() - kMaxEntries;
        for (size_t i = 0; i < toRemove; ++i) {
            m_entries.remove(byAge[i].second);
        }
    }
}

double ResumeHistoryStore::savedPosition(const QString& source) const {
    const auto it = m_entries.constFind(source);
    if (it == m_entries.cend()) {
        return 0.0;
    }
    if (!isResumablePosition(it->positionSeconds, it->durationSeconds)) {
        return 0.0;
    }
    return it->positionSeconds;
}

void ResumeHistoryStore::clearEntry(const QString& source) {
    m_entries.remove(source);
}

void ResumeHistoryStore::clearAll() {
    m_entries.clear();
}

} // namespace memi::settings
