#include "ui/PlaylistPanel.h"

#include "playlist/PlaylistModel.h"

#include <QHBoxLayout>
#include <QMenu>
#include <QVBoxLayout>

namespace memi::ui {

PlaylistPanel::PlaylistPanel(playlist::PlaylistManager* manager, settings::I18nManager* i18n,
                             QWidget* parent)
    : QWidget(parent), m_manager(manager), m_i18n(i18n),
      m_proxyModel(new QSortFilterProxyModel(this)) {
    setObjectName(QStringLiteral("glassPanel"));
    setAttribute(Qt::WA_StyledBackground, true);
    setMinimumWidth(260);
    setMaximumWidth(440);

    m_proxyModel->setSourceModel(m_manager->model());
    m_proxyModel->setFilterCaseSensitivity(Qt::CaseInsensitive);
    m_proxyModel->setFilterRole(Qt::DisplayRole);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(12, 12, 12, 12);
    root->setSpacing(8);

    // Header row: Title + count badge + total duration
    auto* hdrRow = new QHBoxLayout();
    hdrRow->setSpacing(8);
    m_titleLabel = new QLabel(this);
    m_titleLabel->setStyleSheet(QStringLiteral("font-weight: 700; font-size: 14px;"));

    m_countBadge = new QLabel(this);
    m_countBadge->setObjectName(QStringLiteral("queueCountBadge"));

    m_durationLabel = new QLabel(this);
    m_durationLabel->setObjectName(QStringLiteral("mutedSubtitle"));

    hdrRow->addWidget(m_titleLabel);
    hdrRow->addWidget(m_countBadge);
    hdrRow->addWidget(m_durationLabel);
    hdrRow->addStretch(1);
    root->addLayout(hdrRow);

    m_subtitleLabel = new QLabel(this);
    m_subtitleLabel->setObjectName(QStringLiteral("mutedSubtitle"));
    m_subtitleLabel->setWordWrap(true);
    root->addWidget(m_subtitleLabel);

    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setClearButtonEnabled(true);
    root->addWidget(m_searchEdit);

    m_listView = new QListView(this);
    m_listView->setModel(m_proxyModel);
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
    row->setSpacing(5);

    auto makeBtn = [this](const QString& iconText) {
        auto* b = new QToolButton(this);
        b->setText(iconText);
        b->setCursor(Qt::PointingHandCursor);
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

    connect(m_searchEdit, &QLineEdit::textChanged, this, [this](const QString& text) {
        m_proxyModel->setFilterFixedString(text.trimmed());
        const bool unfiltered = text.trimmed().isEmpty();
        m_listView->setDragEnabled(unfiltered);
        m_listView->setAcceptDrops(unfiltered);
        m_upBtn->setEnabled(unfiltered);
        m_downBtn->setEnabled(unfiltered);
    });

    connect(m_listView, &QListView::doubleClicked, this, [this](const QModelIndex& proxyIdx) {
        const QModelIndex srcIdx = m_proxyModel->mapToSource(proxyIdx);
        if (srcIdx.isValid()) {
            emit itemActivated(srcIdx.row());
        }
    });
    connect(m_listView, &QListView::customContextMenuRequested, this,
            &PlaylistPanel::onContextMenu);

    connect(m_addBtn, &QToolButton::clicked, this, &PlaylistPanel::addFilesRequested);
    connect(m_loadBtn, &QToolButton::clicked, this, &PlaylistPanel::loadPlaylistRequested);
    connect(m_saveBtn, &QToolButton::clicked, this, &PlaylistPanel::savePlaylistRequested);
    connect(m_clearBtn, &QToolButton::clicked, this, [this]() { m_manager->clear(); });

    connect(m_removeBtn, &QToolButton::clicked, this, [this]() {
        const int srcRow = currentSourceRow();
        if (srcRow >= 0) {
            m_manager->removeAt(srcRow);
        }
    });
    connect(m_upBtn, &QToolButton::clicked, this, [this]() {
        const int srcRow = currentSourceRow();
        if (srcRow > 0 && m_manager->moveItem(srcRow, srcRow - 1)) {
            const QModelIndex target =
                m_proxyModel->mapFromSource(m_manager->model()->index(srcRow - 1));
            m_listView->setCurrentIndex(target);
        }
    });
    connect(m_downBtn, &QToolButton::clicked, this, [this]() {
        const int srcRow = currentSourceRow();
        if (srcRow >= 0 && srcRow + 1 < m_manager->count() &&
            m_manager->moveItem(srcRow, srcRow + 1)) {
            const QModelIndex target =
                m_proxyModel->mapFromSource(m_manager->model()->index(srcRow + 1));
            m_listView->setCurrentIndex(target);
        }
    });

    auto* model = m_manager->model();
    connect(model, &QAbstractItemModel::rowsInserted, this, &PlaylistPanel::refreshQueueSummary);
    connect(model, &QAbstractItemModel::rowsRemoved, this, &PlaylistPanel::refreshQueueSummary);
    connect(model, &QAbstractItemModel::modelReset, this, &PlaylistPanel::refreshQueueSummary);
    connect(model, &QAbstractItemModel::dataChanged, this, &PlaylistPanel::refreshQueueSummary);

    retranslate();
    refreshQueueSummary();
}

int PlaylistPanel::currentSourceRow() const {
    const QModelIndex proxyIdx = m_listView->currentIndex();
    if (!proxyIdx.isValid()) {
        return -1;
    }
    const QModelIndex srcIdx = m_proxyModel->mapToSource(proxyIdx);
    return srcIdx.isValid() ? srcIdx.row() : -1;
}

void PlaylistPanel::refreshQueueSummary() {
    const int count = m_manager->count();
    double totalSec = 0.0;
    for (int i = 0; i < count; ++i) {
        const double d = m_manager->model()->itemAt(i).durationSeconds;
        if (d > 0.0) {
            totalSec += d;
        }
    }

    if (m_i18n) {
        m_countBadge->setText(m_i18n->trKey(QStringLiteral("queue.tracks_count")).arg(count));
    } else {
        m_countBadge->setText(QStringLiteral("%1 tracks").arg(count));
    }
    const QString formatted = playlist::PlaylistModel::formatDuration(totalSec);
    m_durationLabel->setText(formatted.isEmpty() ? QString()
                                                 : QStringLiteral("• %1").arg(formatted));
}

void PlaylistPanel::onContextMenu(const QPoint& pos) {
    const QModelIndex proxyIdx = m_listView->indexAt(pos);
    const QModelIndex srcIdx = m_proxyModel->mapToSource(proxyIdx);
    if (!srcIdx.isValid()) {
        return;
    }

    QMenu menu(this);
    QAction* playAct = menu.addAction(m_i18n->trKey(QStringLiteral("ctrl.play")));
    QAction* playNextAct = menu.addAction(m_i18n->trKey(QStringLiteral("playlist.play_next")));
    menu.addSeparator();
    QAction* removeAct = menu.addAction(m_i18n->trKey(QStringLiteral("playlist.remove")));

    QAction* chosen = menu.exec(m_listView->viewport()->mapToGlobal(pos));
    if (chosen == playAct) {
        emit itemActivated(srcIdx.row());
    } else if (chosen == playNextAct) {
        const int target = (m_manager->currentIndex() >= 0) ? (m_manager->currentIndex() + 1) : 0;
        if (srcIdx.row() != target && target < m_manager->count()) {
            m_manager->moveItem(srcIdx.row(), target);
        }
    } else if (chosen == removeAct) {
        m_manager->removeAt(srcIdx.row());
    }
}

void PlaylistPanel::retranslate() {
    if (!m_i18n) {
        return;
    }
    m_titleLabel->setText(m_i18n->trKey(QStringLiteral("queue.title")));
    m_subtitleLabel->setText(m_i18n->trKey(QStringLiteral("queue.subtitle")));
    m_searchEdit->setPlaceholderText(m_i18n->trKey(QStringLiteral("queue.search_placeholder")));
    refreshQueueSummary();
    m_addBtn->setToolTip(m_i18n->trKey(QStringLiteral("playlist.add")));
    m_removeBtn->setToolTip(m_i18n->trKey(QStringLiteral("playlist.remove")));
    m_upBtn->setToolTip(m_i18n->trKey(QStringLiteral("playlist.up")));
    m_downBtn->setToolTip(m_i18n->trKey(QStringLiteral("playlist.down")));
    m_loadBtn->setToolTip(m_i18n->trKey(QStringLiteral("playlist.load")));
    m_saveBtn->setToolTip(m_i18n->trKey(QStringLiteral("playlist.save")));
    m_clearBtn->setToolTip(m_i18n->trKey(QStringLiteral("playlist.clear")));
}

} // namespace memi::ui
