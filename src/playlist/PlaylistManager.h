#pragma once

#include "playlist/PlaylistModel.h"
#include "playlist/PlaylistParser.h"

#include <QObject>
#include <QStringList>
#include <QVector>

#include <cstdint>

namespace memi::playlist {

enum class RepeatMode : uint8_t {
    Off = 0,
    One,
    All,
};

enum class AddBehavior : uint8_t {
    AppendOnly = 0,
    PlayFirstAdded,
};

enum class AdvanceReason : uint8_t {
    Manual = 0,
    AutoEndOfFile,
};

enum class LoadMode : uint8_t {
    Replace = 0,
    Append,
};

/**
 * @brief High-level queue and playlist controller supporting shuffle, repeat, and file I/O.
 */
class PlaylistManager final : public QObject {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(PlaylistManager)

  public:
    explicit PlaylistManager(QObject* parent = nullptr);

    [[nodiscard]] PlaylistModel* model() const noexcept { return m_model; }

    [[nodiscard]] RepeatMode repeatMode() const noexcept { return m_repeatMode; }
    void setRepeatMode(RepeatMode mode);
    RepeatMode cycleRepeatMode();

    [[nodiscard]] bool isShuffleEnabled() const noexcept { return m_shuffle; }
    void setShuffleEnabled(bool enabled);

    [[nodiscard]] int currentIndex() const noexcept { return m_model->currentIndex(); }
    [[nodiscard]] int count() const noexcept { return m_model->rowCount(); }
    [[nodiscard]] MediaItem currentItem() const { return m_model->itemAt(m_model->currentIndex()); }

    int addSources(const QStringList& sources, AddBehavior behavior = AddBehavior::AppendOnly);
    int addMediaItems(const QList<MediaItem>& items,
                      AddBehavior behavior = AddBehavior::AppendOnly);
    int enqueueNext(const QString& source);
    void removeAt(int index);
    bool moveItem(int fromIndex, int toIndex);
    void clear();

    int selectIndex(int index);
    int nextIndex(AdvanceReason reason = AdvanceReason::Manual);
    [[nodiscard]] int peekNextIndex(AdvanceReason reason = AdvanceReason::AutoEndOfFile) const;
    int previousIndex();

    [[nodiscard]] PlaylistWriteResult loadPlaylistFile(const QString& filePath,
                                                       LoadMode mode = LoadMode::Replace);
    [[nodiscard]] PlaylistWriteResult savePlaylistFile(const QString& filePath) const;

    [[nodiscard]] static bool isSupportedMediaFile(const QString& filePath);
    [[nodiscard]] static QStringList supportedMediaExtensions();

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
