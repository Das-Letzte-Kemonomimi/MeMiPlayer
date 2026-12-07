#pragma once

#include "playlist/MediaItem.h"

#include <QAbstractListModel>
#include <QList>

namespace memi::playlist {

class PlaylistModel final : public QAbstractListModel {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(PlaylistModel)

  public:
    enum Roles {
        SourceRole = Qt::UserRole + 1,
        TitleRole,
        DurationRole,
        IsCurrentRole,
    };

    explicit PlaylistModel(QObject* parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index,
                                int role = Qt::DisplayRole) const override;

    void setItems(const QList<MediaItem>& items);
    void appendItems(const QList<MediaItem>& items);
    void insertItem(int index, const MediaItem& item);
    void removeAt(int index);
    bool moveItem(int fromIndex, int toIndex);
    void clear();

    void setCurrentIndex(int index);
    [[nodiscard]] int currentIndex() const noexcept { return m_currentIndex; }
    void updateDuration(int index, double seconds);

    [[nodiscard]] const QList<MediaItem>& items() const noexcept { return m_items; }
    [[nodiscard]] MediaItem itemAt(int index) const;

    [[nodiscard]] static QString formatDuration(double seconds);

  private:
    QList<MediaItem> m_items;
    int m_currentIndex = -1;
};

} // namespace memi::playlist
