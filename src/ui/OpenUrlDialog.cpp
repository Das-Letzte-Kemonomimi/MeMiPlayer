#include "ui/OpenUrlDialog.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QStandardPaths>
#include <QVBoxLayout>

namespace memi::ui {

OpenUrlDialog::OpenUrlDialog(int initialMaxHeight, settings::I18nManager* i18n, QWidget* parent)
    : QDialog(parent), m_i18n(i18n) {
    setWindowTitle(m_i18n->trKey(QStringLiteral("dlg.url.title")));
    resize(520, 200);

    auto* root = new QVBoxLayout(this);
    auto* form = new QFormLayout();

    m_urlEdit = new QLineEdit(this);
    m_urlEdit->setPlaceholderText(QStringLiteral("https://... / rtsp://... / dvd:// / bd://"));
    form->addRow(m_i18n->trKey(QStringLiteral("dlg.url.label")), m_urlEdit);

    m_qualityCombo = new QComboBox(this);
    m_qualityCombo->addItem(QStringLiteral("Best (Unrestricted)"), 0);
    m_qualityCombo->addItem(QStringLiteral("2160p (4K)"), 2160);
    m_qualityCombo->addItem(QStringLiteral("1080p (Full HD)"), 1080);
    m_qualityCombo->addItem(QStringLiteral("720p (HD)"), 720);
    m_qualityCombo->addItem(QStringLiteral("480p"), 480);
    m_qualityCombo->addItem(QStringLiteral("Audio Only"), 1);
    const int idx = m_qualityCombo->findData(initialMaxHeight);
    m_qualityCombo->setCurrentIndex(idx >= 0 ? idx : 2);
    form->addRow(m_i18n->trKey(QStringLiteral("dlg.url.quality")), m_qualityCombo);

    m_enqueueCheck = new QCheckBox(m_i18n->trKey(QStringLiteral("dlg.url.enqueue")), this);
    form->addRow(QString(), m_enqueueCheck);

    root->addLayout(form);

    const bool hasYtDlp = !QStandardPaths::findExecutable(QStringLiteral("yt-dlp")).isEmpty();
    auto* ytdlpLabel = new QLabel(m_i18n->trKey(hasYtDlp ? QStringLiteral("dlg.url.ytdlp_ok")
                                                         : QStringLiteral("dlg.url.ytdlp_missing")),
                                  this);
    ytdlpLabel->setStyleSheet(hasYtDlp ? QStringLiteral("color: #34d399;")
                                       : QStringLiteral("color: #f59e0b;"));
    root->addWidget(ytdlpLabel);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText(m_i18n->trKey(QStringLiteral("common.ok")));
    buttons->button(QDialogButtonBox::Cancel)
        ->setText(m_i18n->trKey(QStringLiteral("common.cancel")));
    root->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

QString OpenUrlDialog::url() const {
    return m_urlEdit->text().trimmed();
}

int OpenUrlDialog::maxHeight() const {
    return m_qualityCombo->currentData().toInt();
}

bool OpenUrlDialog::enqueue() const {
    return m_enqueueCheck->isChecked();
}

} // namespace memi::ui
