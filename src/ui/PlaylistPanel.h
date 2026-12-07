#pragma once

#include "playlist/PlaylistManager.h"
#include "settings/I18nManager.h"

#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QSortFilterProxyModel>
#include <QToolButton>
#include <QWidget>

namespace memi::ui {

/**
 * @brief Auralune-inspired dockable queue and playlist management panel with live filtering.
 */
class PlaylistPanel final : public QWidget {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(PlaylistPanel)

  public:
    explicit PlaylistPanel(playlist::PlaylistManager* manager, settings::I18nManager* i18n,
                           QWidget* parent = nullptr);

    void retranslate();
    void refreshQueueSummary();

  signals:
    void itemActivated(int index);
    void addFilesRequested();
    void loadPlaylistRequested();
    void savePlaylistRequested();

  private slots:
    void onContextMenu(const QPoint& pos);

  private:
    int currentSourceRow() const;

    playlist::PlaylistManager* m_manager = nullptr;
    settings::I18nManager* m_i18n = nullptr;
    QSortFilterProxyModel* m_proxyModel = nullptr;

    QLabel* m_titleLabel = nullptr;
    QLabel* m_countBadge = nullptr;
    QLabel* m_durationLabel = nullptr;
    QLabel* m_subtitleLabel = nullptr;
    QLineEdit* m_searchEdit = nullptr;
    QListView* m_listView = nullptr;
    QToolButton* m_addBtn = nullptr;
    QToolButton* m_removeBtn = nullptr;
    QToolButton* m_upBtn = nullptr;
    QToolButton* m_downBtn = nullptr;
    QToolButton* m_loadBtn = nullptr;
    QToolButton* m_saveBtn = nullptr;
    QToolButton* m_clearBtn = nullptr;
};

} // namespace memi::ui
