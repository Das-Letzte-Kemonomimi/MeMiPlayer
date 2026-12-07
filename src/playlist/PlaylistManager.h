#pragma once

#include "playlist/PlaylistModel.h"

#include <QObject>
#include <QStringList>
#include <QVector>

namespace memi::playlist {

enum class RepeatMode { Off, One, All };

/**
 * @brief High-level queue and playlist controller supporting shuffle, repeat, and file I/O.
 */
class PlaylistManager final : public QObject {
    Q_OBJECT

  public:
    explicit PlaylistManager(QObject* parent = nullptr);

    PlaylistModel* model() const { return m_model; }

    RepeatMode repeatMode() const { return m_repeatMode; }
    void setRepeatMode(RepeatMode mode);
    RepeatMode cycleRepeatMode();

    bool isShuffleEnabled() const { return m_shuffle; }
    void setShuffleEnabled(bool enabled);

    int currentIndex() const { return m_model->currentIndex(); }
    int count() const { return m_model->rowCount(); }
    MediaItem currentItem() const { return m_model->itemAt(m_model->currentIndex()); }

    int addSources(const QStringList& sources, bool playFirstAdded = false);
    int enqueueNext(const QString& source);
    void removeAt(int index);
    bool moveItem(int fromIndex, int toIndex);
    void clear();

    int selectIndex(int index);
    int nextIndex(bool autoAdvance = false);
    int previousIndex();

    bool loadPlaylistFile(const QString& filePath, bool replaceExisting = true,
                          QString* errorOut = nullptr);
    bool savePlaylistFile(const QString& filePath, QString* errorOut = nullptr) const;

    static bool isSupportedMediaFile(const QString& filePath);
    static QStringList supportedMediaExtensions();

  signals:
    void currentItemChanged(int index, const memi::playlist::MediaItem& item);
    void repeatModeChanged(memi::playlist::RepeatMode mode);
    void shuffleChanged(bool enabled);
    void playlistModified();

  private:
    void rebuildShuffleOrder();

    PlaylistModel* m_model = nullptr;
    RepeatMode m_repeatMode = RepeatMode::Off;
    bool m_shuffle = false;
    QVector<int> m_shuffleOrder;
};

} // namespace memi::playlist
