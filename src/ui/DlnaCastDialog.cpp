#include "ui/DlnaCastDialog.h"

#include "app/SourcePrivacy.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

namespace memi::ui {

DlnaCastDialog::DlnaCastDialog(DlnaCastController* controller, QString mediaSource,
                               settings::I18nManager* i18n, QWidget* parent)
    : QDialog(parent), m_controller(controller), m_mediaSource(std::move(mediaSource)),
      m_i18n(i18n), m_rendererList(new QListWidget(this)), m_statusLabel(new QLabel(this)),
      m_castButton(new QPushButton(m_i18n->trKey(QStringLiteral("dlna.cast")), this)) {
    setWindowTitle(m_i18n->trKey(QStringLiteral("dlna.title")));
    resize(460, 340);
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(m_rendererList, 1);
    layout->addWidget(m_statusLabel);

    auto* buttons = new QHBoxLayout();
    auto* refreshButton = new QPushButton(m_i18n->trKey(QStringLiteral("dlna.refresh")), this);
    auto* closeButton = new QPushButton(m_i18n->trKey(QStringLiteral("common.close")), this);
    buttons->addWidget(refreshButton);
    buttons->addStretch(1);
    buttons->addWidget(m_castButton);
    buttons->addWidget(closeButton);
    layout->addLayout(buttons);

    m_castButton->setEnabled(false);
    connect(m_rendererList, &QListWidget::currentRowChanged, this,
            [this](int row) { m_castButton->setEnabled(row >= 0); });
    connect(m_rendererList, &QListWidget::itemDoubleClicked, this, [this]() { castSelected(); });
    connect(refreshButton, &QPushButton::clicked, m_controller, &DlnaCastController::discover);
    connect(m_castButton, &QPushButton::clicked, this, &DlnaCastDialog::castSelected);
    connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);
    connect(m_controller, &DlnaCastController::renderersChanged, this,
            &DlnaCastDialog::refreshRenderers);
    connect(m_controller, &DlnaCastController::statusChanged, m_statusLabel, &QLabel::setText);
    connect(m_controller, &DlnaCastController::operationFailed, m_statusLabel, &QLabel::setText);

    m_statusLabel->setText(m_i18n->trKey(QStringLiteral("dlna.searching")));
    m_controller->discover();
}

void DlnaCastDialog::refreshRenderers() {
    const QString selectedId = m_rendererList->currentItem()
                                   ? m_rendererList->currentItem()->data(Qt::UserRole).toString()
                                   : QString();
    m_rendererList->clear();
    const QList<DlnaRenderer> renderers = m_controller->renderers();
    for (const DlnaRenderer& renderer : renderers) {
        auto* item = new QListWidgetItem(renderer.name, m_rendererList);
        item->setData(Qt::UserRole, renderer.id);
        if (renderer.id == selectedId) {
            m_rendererList->setCurrentItem(item);
        }
    }
    if (renderers.isEmpty() && !selectedId.isEmpty()) {
        m_statusLabel->setText(m_i18n->trKey(QStringLiteral("dlna.no_players")));
    }
}

void DlnaCastDialog::castSelected() {
    const QListWidgetItem* item = m_rendererList->currentItem();
    if (!item) {
        m_statusLabel->setText(m_i18n->trKey(QStringLiteral("dlna.select_player")));
        return;
    }
    if (m_mediaSource.isEmpty()) {
        m_statusLabel->setText(m_i18n->trKey(QStringLiteral("dlna.no_media")));
        return;
    }
    if (app::sourceContainsCredentials(m_mediaSource) &&
        QMessageBox::warning(this, m_i18n->trKey(QStringLiteral("dlna.private_source_title")),
                             m_i18n->trKey(QStringLiteral("dlna.private_source_warning")),
                             QMessageBox::Yes | QMessageBox::Cancel,
                             QMessageBox::Cancel) != QMessageBox::Yes) {
        return;
    }
    m_controller->castTo(item->data(Qt::UserRole).toString(), m_mediaSource);
}

} // namespace memi::ui
