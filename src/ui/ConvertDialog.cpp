#include "ui/ConvertDialog.h"

#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>

namespace memi::ui {

ConvertDialog::ConvertDialog(const QString& initialSource, double durationSeconds,
                             settings::I18nManager* i18n, QWidget* parent)
    : QDialog(parent), m_i18n(i18n), m_converter(new engine::MediaConverter(this)),
      m_durationSeconds(durationSeconds) {
    setWindowTitle(m_i18n->trKey(QStringLiteral("dlg.convert.title")));
    resize(540, 240);

    auto* root = new QVBoxLayout(this);
    auto* form = new QFormLayout();

    auto* srcRow = new QHBoxLayout();
    m_sourceEdit = new QLineEdit(initialSource, this);
    auto* srcBrowse = new QPushButton(m_i18n->trKey(QStringLiteral("common.browse")), this);
    srcRow->addWidget(m_sourceEdit, 1);
    srcRow->addWidget(srcBrowse);
    form->addRow(m_i18n->trKey(QStringLiteral("dlg.convert.source")), srcRow);

    auto* dstRow = new QHBoxLayout();
    QString defaultOut;
    if (!initialSource.isEmpty()) {
        const QFileInfo fi(initialSource);
        if (fi.exists()) {
            defaultOut = fi.absolutePath() + QLatin1Char('/') + fi.completeBaseName() +
                         QStringLiteral("_converted.mp4");
        }
    }
    m_destEdit = new QLineEdit(defaultOut, this);
    auto* dstBrowse = new QPushButton(m_i18n->trKey(QStringLiteral("common.browse")), this);
    dstRow->addWidget(m_destEdit, 1);
    dstRow->addWidget(dstBrowse);
    form->addRow(m_i18n->trKey(QStringLiteral("dlg.convert.dest")), dstRow);

    m_formatCombo = new QComboBox(this);
    m_formatCombo->addItem(QStringLiteral("MP4 (Stream Copy - Fast)"),
                           static_cast<int>(engine::ConvertFormat::Mp4Copy));
    m_formatCombo->addItem(QStringLiteral("MP4 (H.264 + AAC)"),
                           static_cast<int>(engine::ConvertFormat::Mp4H264));
    m_formatCombo->addItem(QStringLiteral("MKV (Stream Copy)"),
                           static_cast<int>(engine::ConvertFormat::MkvCopy));
    m_formatCombo->addItem(QStringLiteral("WebM (VP9 + Opus)"),
                           static_cast<int>(engine::ConvertFormat::WebmVp9));
    m_formatCombo->addItem(QStringLiteral("MP3 Audio"),
                           static_cast<int>(engine::ConvertFormat::Mp3Audio));
    m_formatCombo->addItem(QStringLiteral("FLAC Lossless Audio"),
                           static_cast<int>(engine::ConvertFormat::FlacAudio));
    form->addRow(m_i18n->trKey(QStringLiteral("dlg.convert.format")), m_formatCombo);

    root->addLayout(form);

    m_progress = new QProgressBar(this);
    m_progress->setRange(0, 100);
    m_progress->setValue(0);
    root->addWidget(m_progress);

    m_statusLabel = new QLabel(this);
    root->addWidget(m_statusLabel);

    auto* actionRow = new QHBoxLayout();
    m_startBtn = new QPushButton(m_i18n->trKey(QStringLiteral("dlg.convert.start")), this);
    m_cancelBtn = new QPushButton(m_i18n->trKey(QStringLiteral("dlg.convert.cancel")), this);
    m_cancelBtn->setEnabled(false);
    auto* closeBtn = new QPushButton(m_i18n->trKey(QStringLiteral("common.close")), this);

    actionRow->addWidget(m_startBtn);
    actionRow->addWidget(m_cancelBtn);
    actionRow->addStretch(1);
    actionRow->addWidget(closeBtn);
    root->addLayout(actionRow);

    connect(srcBrowse, &QPushButton::clicked, this, [this]() {
        const QString f = QFileDialog::getOpenFileName(this);
        if (!f.isEmpty()) {
            m_sourceEdit->setText(f);
        }
    });
    connect(dstBrowse, &QPushButton::clicked, this, [this]() {
        const QString f = QFileDialog::getSaveFileName(this);
        if (!f.isEmpty()) {
            m_destEdit->setText(f);
        }
    });
    connect(m_startBtn, &QPushButton::clicked, this, &ConvertDialog::onStartClicked);
    connect(m_cancelBtn, &QPushButton::clicked, this, &ConvertDialog::onCancelClicked);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::reject);

    connect(m_converter, &engine::MediaConverter::progressChanged, this,
            [this](int pct, const QString& line) {
                m_progress->setValue(pct);
                m_statusLabel->setText(line);
            });
    connect(m_converter, &engine::MediaConverter::finished, this,
            [this](bool ok, const QString& msg) {
                m_startBtn->setEnabled(true);
                m_cancelBtn->setEnabled(false);
                m_statusLabel->setText(ok ? QStringLiteral("✓ %1").arg(msg)
                                          : QStringLiteral("✗ %1").arg(msg));
            });
}

void ConvertDialog::onStartClicked() {
    const QString src = m_sourceEdit->text().trimmed();
    const QString dst = m_destEdit->text().trimmed();
    if (src.isEmpty() || dst.isEmpty()) {
        return;
    }
    const auto fmt = static_cast<engine::ConvertFormat>(m_formatCombo->currentData().toInt());
    m_progress->setValue(0);
    if (m_converter->start(src, dst, fmt, m_durationSeconds)) {
        m_startBtn->setEnabled(false);
        m_cancelBtn->setEnabled(true);
    }
}

void ConvertDialog::onCancelClicked() {
    m_converter->cancel();
}

} // namespace memi::ui
