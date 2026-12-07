#include "ui/FormatsDialog.h"

#include <QDialogButtonBox>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>

namespace memi::ui {

FormatsDialog::FormatsDialog(const engine::MpvPlayerEngine* engine, settings::I18nManager* i18n,
                             QWidget* parent)
    : QDialog(parent) {
    setWindowTitle(i18n->trKey(QStringLiteral("dlg.formats.title")));
    resize(640, 480);

    auto* root = new QVBoxLayout(this);

    const auto decoders = engine ? engine->supportedDecoders() : QList<engine::CodecEntry>{};
    const auto demuxers = engine ? engine->supportedDemuxers() : QList<QString>{};

    auto* summary = new QLabel(i18n->trKey(QStringLiteral("dlg.formats.summary"))
                                   .arg(decoders.size())
                                   .arg(demuxers.size()),
                               this);
    summary->setWordWrap(true);
    root->addWidget(summary);

    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText(i18n->trKey(QStringLiteral("dlg.formats.search")));
    root->addWidget(m_searchEdit);

    auto* tabs = new QTabWidget(this);

    m_decodersTable = new QTableWidget(decoders.size(), 2, this);
    m_decodersTable->setHorizontalHeaderLabels(
        {QStringLiteral("Codec"), QStringLiteral("Description")});
    m_decodersTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_decodersTable->horizontalHeader()->setStretchLastSection(true);
    m_decodersTable->verticalHeader()->setVisible(false);
    m_decodersTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    for (int i = 0; i < decoders.size(); ++i) {
        m_decodersTable->setItem(i, 0, new QTableWidgetItem(decoders[i].codec));
        m_decodersTable->setItem(i, 1, new QTableWidgetItem(decoders[i].description));
    }
    tabs->addTab(m_decodersTable, QStringLiteral("Decoders (%1)").arg(decoders.size()));

    m_demuxersList = new QListWidget(this);
    m_demuxersList->addItems(demuxers);
    tabs->addTab(m_demuxersList, QStringLiteral("Containers / Demuxers (%1)").arg(demuxers.size()));

    root->addWidget(tabs, 1);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    buttons->button(QDialogButtonBox::Close)->setText(i18n->trKey(QStringLiteral("common.close")));
    root->addWidget(buttons);

    connect(m_searchEdit, &QLineEdit::textChanged, this, &FormatsDialog::applyFilter);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::accept);
}

void FormatsDialog::applyFilter(const QString& query) {
    const QString needle = query.trimmed().toLower();
    for (int r = 0; r < m_decodersTable->rowCount(); ++r) {
        const QString c = m_decodersTable->item(r, 0)->text().toLower();
        const QString d = m_decodersTable->item(r, 1)->text().toLower();
        const bool match = needle.isEmpty() || c.contains(needle) || d.contains(needle);
        m_decodersTable->setRowHidden(r, !match);
    }
    for (int i = 0; i < m_demuxersList->count(); ++i) {
        auto* item = m_demuxersList->item(i);
        const bool match = needle.isEmpty() || item->text().toLower().contains(needle);
        item->setHidden(!match);
    }
}

} // namespace memi::ui
