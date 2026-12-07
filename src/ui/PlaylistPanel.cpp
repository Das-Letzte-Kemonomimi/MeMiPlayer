#include "ui/PlaylistPanel.h"

#include <QHBoxLayout>
#include <QMenu>
#include <QVBoxLayout>

namespace memi::ui {

PlaylistPanel::PlaylistPanel(playlist::PlaylistManager* manager, settings::I18nManager* i18n,
                             QWidget* parent)
    : QWidget(parent), m_manager(manager), m_i18n(i18n) {
    setObjectName(QStringLiteral("glassPanel"));
    setAttribute(Qt::WA_StyledBackground, true);
    setMinimumWidth(240);
    setMaximumWidth(420);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(10, 10, 10, 10);
    root->setSpacing(8);

    m_titleLabel = new QLabel(this);
    m_titleLabel->setStyleSheet(QStringLiteral("font-weight: bold; font-size: 13px;"));
    root->addWidget(m_titleLabel);

    m_listView = new QListView(this);
    m_listView->setModel(m_manager->model());
    m_listView->setAlternatingRowColors(false);
    m_listView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_listView->setDragEnabled(true);
    m_listView->setAcceptDrops(true);
    m_listView->setDropIndicatorShown(true);
    m_listView->setDragDropMode(QAbstractItemView::InternalMove);
    m_listView->setDefaultDropAction(Qt::MoveAction);
    m_listView->setContextMenuPolicy(Qt::CustomContextMenu);
    root->addWidget(m_listView, 1);

    auto* row = new QHBoxLayout();
    row->setSpacing(4);

    auto makeBtn = [this](const QString& iconText) {
        auto* b = new QToolButton(this);
        b->setText(iconText);
        return b;
    };

    m_addBtn = makeBtn(QStringLiteral("+"));
    m_removeBtn = makeBtn(QStringLiteral("−"));
    m_upBtn = makeBtn(QStringLiteral("↑"));
    m_downBtn = makeBtn(QStringLiteral("↓"));
    m_loadBtn = makeBtn(QStringLiteral("⏏"));
    m_saveBtn = makeBtn(QStringLiteral("⤓"));
    m_clearBtn = makeBtn(QStringLiteral("✕"));

    row->addWidget(m_addBtn);
    row->addWidget(m_removeBtn);
    row->addWidget(m_upBtn);
    row->addWidget(m_downBtn);
    row->addStretch(1);
    row->addWidget(m_loadBtn);
    row->addWidget(m_saveBtn);
    row->addWidget(m_clearBtn);
    root->addLayout(row);

    connect(m_listView, &QListView::doubleClicked, this, [this](const QModelIndex& idx) {
        if (idx.isValid()) {
            emit itemActivated(idx.row());
        }
    });
    connect(m_listView, &QListView::customContextMenuRequested, this,
            &PlaylistPanel::onContextMenu);

    connect(m_addBtn, &QToolButton::clicked, this, &PlaylistPanel::addFilesRequested);
    connect(m_loadBtn, &QToolButton::clicked, this, &PlaylistPanel::loadPlaylistRequested);
    connect(m_saveBtn, &QToolButton::clicked, this, &PlaylistPanel::savePlaylistRequested);
    connect(m_clearBtn, &QToolButton::clicked, this, [this]() { m_manager->clear(); });

    connect(m_removeBtn, &QToolButton::clicked, this, [this]() {
        const QModelIndex idx = m_listView->currentIndex();
        if (idx.isValid()) {
            m_manager->removeAt(idx.row());
        }
    });
    connect(m_upBtn, &QToolButton::clicked, this, [this]() {
        const QModelIndex idx = m_listView->currentIndex();
        if (idx.isValid() && idx.row() > 0) {
            if (m_manager->moveItem(idx.row(), idx.row() - 1)) {
                m_listView->setCurrentIndex(m_manager->model()->index(idx.row() - 1));
            }
        }
    });
    connect(m_downBtn, &QToolButton::clicked, this, [this]() {
        const QModelIndex idx = m_listView->currentIndex();
        if (idx.isValid() && idx.row() + 1 < m_manager->count()) {
            if (m_manager->moveItem(idx.row(), idx.row() + 1)) {
                m_listView->setCurrentIndex(m_manager->model()->index(idx.row() + 1));
            }
        }
    });

    retranslate();
}

void PlaylistPanel::onContextMenu(const QPoint& pos) {
    const QModelIndex idx = m_listView->indexAt(pos);
    if (!idx.isValid()) {
        return;
    }

    QMenu menu(this);
    QAction* playAct = menu.addAction(m_i18n->trKey(QStringLiteral("ctrl.play")));
    QAction* playNextAct = menu.addAction(m_i18n->trKey(QStringLiteral("playlist.play_next")));
    menu.addSeparator();
    QAction* removeAct = menu.addAction(m_i18n->trKey(QStringLiteral("playlist.remove")));

    QAction* chosen = menu.exec(m_listView->viewport()->mapToGlobal(pos));
    if (chosen == playAct) {
        emit itemActivated(idx.row());
    } else if (chosen == playNextAct) {
        const int target = (m_manager->currentIndex() >= 0) ? (m_manager->currentIndex() + 1) : 0;
        if (idx.row() != target && target < m_manager->count()) {
            m_manager->moveItem(idx.row(), target);
        }
    } else if (chosen == removeAct) {
        m_manager->removeAt(idx.row());
    }
}

void PlaylistPanel::retranslate() {
    if (!m_i18n) {
        return;
    }
    m_titleLabel->setText(m_i18n->trKey(QStringLiteral("playlist.title")));
    m_addBtn->setToolTip(m_i18n->trKey(QStringLiteral("playlist.add")));
    m_removeBtn->setToolTip(m_i18n->trKey(QStringLiteral("playlist.remove")));
    m_upBtn->setToolTip(m_i18n->trKey(QStringLiteral("playlist.up")));
    m_downBtn->setToolTip(m_i18n->trKey(QStringLiteral("playlist.down")));
    m_loadBtn->setToolTip(m_i18n->trKey(QStringLiteral("playlist.load")));
    m_saveBtn->setToolTip(m_i18n->trKey(QStringLiteral("playlist.save")));
    m_clearBtn->setToolTip(m_i18n->trKey(QStringLiteral("playlist.clear")));
}

} // namespace memi::ui
