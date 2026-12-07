#pragma once

#include "playlist/MediaItem.h"

#include <QAbstractListModel>
#include <QList>
#include <QMimeData>
#include <QStringList>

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
    [[nodiscard]] Qt::ItemFlags flags(const QModelIndex& index) const override;
    [[nodiscard]] Qt::DropActions supportedDropActions() const override;
    [[nodiscard]] QStringList mimeTypes() const override;
    [[nodiscard]] QMimeData* mimeData(const QModelIndexList& indexes) const override;
    bool dropMimeData(const QMimeData* data, Qt::DropAction action, int row, int column,
                      const QModelIndex& parent) override;

  signals:
    void itemsReordered();

  public:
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
