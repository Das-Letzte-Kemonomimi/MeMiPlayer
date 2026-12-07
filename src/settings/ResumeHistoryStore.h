#pragma once

#include <QHash>
#include <QString>

namespace memi::settings {

struct ResumeEntry {
    double positionSeconds = 0.0;
    double durationSeconds = 0.0;
    qint64 updatedEpochSec = 0;
};

/**
 * @brief JSON-backed store remembering the last playback position for each video/audio source.
 */
class ResumeHistoryStore {
  public:
    explicit ResumeHistoryStore(QString storageFilePath = {});

    void load();
    bool save() const;

    void recordPosition(const QString& source, double positionSeconds, double durationSeconds);
    double savedPosition(const QString& source) const;
    void clearEntry(const QString& source);
    void clearAll();

    static bool isResumablePosition(double positionSeconds, double durationSeconds);
    static QString defaultStoragePath();

  private:
    QString m_storagePath;
    QHash<QString, ResumeEntry> m_entries;
};

} // namespace memi::settings
