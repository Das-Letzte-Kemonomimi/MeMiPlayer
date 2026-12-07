#pragma once

#include "playlist/PlaylistManager.h"
#include "settings/I18nManager.h"

#include <QLabel>
#include <QListView>
#include <QToolButton>
#include <QWidget>

namespace memi::ui {

/**
 * @brief Dockable/collapsible queue and playlist management panel.
 */
class PlaylistPanel final : public QWidget {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(PlaylistPanel)

  public:
    explicit PlaylistPanel(playlist::PlaylistManager* manager, settings::I18nManager* i18n,
                           QWidget* parent = nullptr);

    void retranslate();

  signals:
    void itemActivated(int index);
    void addFilesRequested();
    void loadPlaylistRequested();
    void savePlaylistRequested();

  private slots:
    void onContextMenu(const QPoint& pos);

  private:
    playlist::PlaylistManager* m_manager = nullptr;
    settings::I18nManager* m_i18n = nullptr;

    QLabel* m_titleLabel = nullptr;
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
