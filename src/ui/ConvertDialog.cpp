#include "ui/ConvertDialog.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QVBoxLayout>

namespace memi::ui {

ConvertDialog::ConvertDialog(const QString& initialSource, double durationSeconds,
                             settings::I18nManager* i18n, QWidget* parent, double initialStartSec,
                             double initialEndSec)
    : QDialog(parent), m_i18n(i18n), m_converter(new engine::MediaConverter(this)),
      m_durationSeconds(durationSeconds) {
    setWindowTitle(m_i18n->trKey(QStringLiteral("dlg.convert.title")));
    resize(640, 440);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(16, 16, 16, 16);
    root->setSpacing(12);

    // Card 1: Source & Destination paths
    auto* ioCard = new QFrame(this);
    ioCard->setObjectName(QStringLiteral("glassCard"));
    ioCard->setAttribute(Qt::WA_StyledBackground, true);
    auto* ioForm = new QFormLayout(ioCard);
    ioForm->setContentsMargins(14, 14, 14, 14);
    ioForm->setSpacing(10);

    auto* srcRow = new QHBoxLayout();
    m_sourceEdit = new QLineEdit(initialSource, ioCard);
    auto* srcBrowse = new QPushButton(m_i18n->trKey(QStringLiteral("common.browse")), ioCard);
    srcRow->addWidget(m_sourceEdit, 1);
    srcRow->addWidget(srcBrowse);
    ioForm->addRow(m_i18n->trKey(QStringLiteral("dlg.convert.source")), srcRow);

    auto* dstRow = new QHBoxLayout();
    QString defaultOut;
    if (!initialSource.isEmpty() && !initialSource.contains(QStringLiteral("://"))) {
        const QFileInfo fi(initialSource);
        if (!fi.completeBaseName().isEmpty()) {
            const QString dir = fi.path().isEmpty() || fi.path() == QStringLiteral(".")
                                    ? fi.absolutePath()
                                    : fi.path();
            defaultOut =
                dir + QLatin1Char('/') + fi.completeBaseName() + QStringLiteral("_converted.mp4");
        }
    }
    m_destEdit = new QLineEdit(defaultOut, ioCard);
    auto* dstBrowse = new QPushButton(m_i18n->trKey(QStringLiteral("common.browse")), ioCard);
    dstRow->addWidget(m_destEdit, 1);
    dstRow->addWidget(dstBrowse);
    ioForm->addRow(m_i18n->trKey(QStringLiteral("dlg.convert.dest")), dstRow);

    auto* trimRow = new QHBoxLayout();
    trimRow->setSpacing(8);
    m_startSpin = new QDoubleSpinBox(ioCard);
    m_startSpin->setRange(0.0, 86400.0);
    m_startSpin->setDecimals(2);
    m_startSpin->setSuffix(QStringLiteral(" s"));
    m_startSpin->setValue(initialStartSec > 0.0 ? initialStartSec : 0.0);

    m_endSpin = new QDoubleSpinBox(ioCard);
    m_endSpin->setRange(0.0, 86400.0);
    m_endSpin->setDecimals(2);
    m_endSpin->setSuffix(QStringLiteral(" s"));
    m_endSpin->setSpecialValueText(QStringLiteral("Full"));
    m_endSpin->setValue(initialEndSec > 0.0 ? initialEndSec : 0.0);

    trimRow->addWidget(new QLabel(m_i18n->trKey(QStringLiteral("dlg.convert.trim_from")), ioCard));
    trimRow->addWidget(m_startSpin, 1);
    trimRow->addWidget(new QLabel(m_i18n->trKey(QStringLiteral("dlg.convert.trim_to")), ioCard));
    trimRow->addWidget(m_endSpin, 1);
    ioForm->addRow(m_i18n->trKey(QStringLiteral("dlg.convert.trim_range")), trimRow);
    root->addWidget(ioCard);

    // Card 2: Video / Audio category, quick format chips, full format list, and quality preset
    auto* formatCard = new QFrame(this);
    formatCard->setObjectName(QStringLiteral("glassCard"));
    formatCard->setAttribute(Qt::WA_StyledBackground, true);
    auto* formatLay = new QVBoxLayout(formatCard);
    formatLay->setContentsMargins(14, 14, 14, 14);
    formatLay->setSpacing(10);

    auto* catRow = new QHBoxLayout();
    catRow->setSpacing(8);
    m_videoTabBtn = new QToolButton(formatCard);
    m_videoTabBtn->setObjectName(QStringLiteral("formatChip"));
    m_videoTabBtn->setText(m_i18n->trKey(QStringLiteral("dlg.convert.video_tab")));
    m_videoTabBtn->setCheckable(true);
    m_videoTabBtn->setChecked(true);

    m_audioTabBtn = new QToolButton(formatCard);
    m_audioTabBtn->setObjectName(QStringLiteral("formatChip"));
    m_audioTabBtn->setText(m_i18n->trKey(QStringLiteral("dlg.convert.audio_tab")));
    m_audioTabBtn->setCheckable(true);

    auto* catGroup = new QButtonGroup(this);
    catGroup->setExclusive(true);
    catGroup->addButton(m_videoTabBtn, static_cast<int>(engine::ConvertCategory::Video));
    catGroup->addButton(m_audioTabBtn, static_cast<int>(engine::ConvertCategory::Audio));

    catRow->addWidget(m_videoTabBtn);
    catRow->addWidget(m_audioTabBtn);
    catRow->addStretch(1);
    formatLay->addLayout(catRow);

    auto* presetLabel =
        new QLabel(m_i18n->trKey(QStringLiteral("dlg.convert.quick_presets")), formatCard);
    formatLay->addWidget(presetLabel);

    m_presetGroup = new QButtonGroup(this);
    m_presetGroup->setExclusive(true);
    m_presetRow = new QHBoxLayout();
    m_presetRow->setSpacing(6);
    formatLay->addLayout(m_presetRow);

    auto* detailsForm = new QFormLayout();
    detailsForm->setSpacing(8);
    m_formatCombo = new QComboBox(formatCard);
    detailsForm->addRow(m_i18n->trKey(QStringLiteral("dlg.convert.format")), m_formatCombo);

    m_qualityCombo = new QComboBox(formatCard);
    m_qualityCombo->addItem(m_i18n->trKey(QStringLiteral("dlg.convert.quality_fast")),
                            static_cast<int>(engine::ConvertQuality::Fast));
    m_qualityCombo->addItem(m_i18n->trKey(QStringLiteral("dlg.convert.quality_balanced")),
                            static_cast<int>(engine::ConvertQuality::Balanced));
    m_qualityCombo->addItem(m_i18n->trKey(QStringLiteral("dlg.convert.quality_high")),
                            static_cast<int>(engine::ConvertQuality::High));
    m_qualityCombo->setCurrentIndex(1); // Balanced default
    detailsForm->addRow(m_i18n->trKey(QStringLiteral("dlg.convert.quality")), m_qualityCombo);
    formatLay->addLayout(detailsForm);
    root->addWidget(formatCard);

    // Card 3: Progress & status
    m_progress = new QProgressBar(this);
    m_progress->setRange(0, 100);
    m_progress->setValue(0);
    root->addWidget(m_progress);

    m_statusLabel = new QLabel(this);
    root->addWidget(m_statusLabel);

    auto* actionRow = new QHBoxLayout();
    m_startBtn = new QPushButton(m_i18n->trKey(QStringLiteral("dlg.convert.start")), this);
    m_startBtn->setObjectName(QStringLiteral("primaryCta"));
    m_cancelBtn = new QPushButton(m_i18n->trKey(QStringLiteral("dlg.convert.cancel")), this);
    m_cancelBtn->setEnabled(false);
    auto* closeBtn = new QPushButton(m_i18n->trKey(QStringLiteral("common.close")), this);

    actionRow->addWidget(m_startBtn);
    actionRow->addWidget(m_cancelBtn);
    actionRow->addStretch(1);
    actionRow->addWidget(closeBtn);
    root->addLayout(actionRow);

    setCategory(engine::ConvertCategory::Video);

    connect(m_videoTabBtn, &QToolButton::clicked, this,
            [this]() { setCategory(engine::ConvertCategory::Video); });
    connect(m_audioTabBtn, &QToolButton::clicked, this,
            [this]() { setCategory(engine::ConvertCategory::Audio); });

    connect(m_formatCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int idx) {
                if (idx < 0) {
                    return;
                }
                const auto fmt =
                    static_cast<engine::ConvertFormat>(m_formatCombo->currentData().toInt());
                updateDestinationExtension(fmt);
                for (auto* btn : m_presetButtons) {
                    const int id = m_presetGroup->id(btn);
                    btn->setChecked(id == static_cast<int>(fmt));
                }
            });

    connect(srcBrowse, &QPushButton::clicked, this, [this]() {
        const QString f = QFileDialog::getOpenFileName(this);
        if (!f.isEmpty()) {
            m_sourceEdit->setText(f);
            if (m_destEdit->text().trimmed().isEmpty()) {
                const QFileInfo fi(f);
                const auto spec = engine::MediaConverter::specFor(currentFormat());
                m_destEdit->setText(fi.absolutePath() + QLatin1Char('/') + fi.completeBaseName() +
                                    QStringLiteral("_converted.") + spec.extension);
            }
        }
    });
    connect(dstBrowse, &QPushButton::clicked, this, [this]() {
        const auto spec = engine::MediaConverter::specFor(currentFormat());
        const QString filter =
            QStringLiteral("%1 (*.%2);;All Files (*)").arg(spec.id.toUpper(), spec.extension);
        const QString f = QFileDialog::getSaveFileName(this, QString(), m_destEdit->text(), filter);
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

void ConvertDialog::setCategory(engine::ConvertCategory category) {
    m_category = category;
    m_formatCombo->blockSignals(true);
    m_formatCombo->clear();

    const QList<engine::ConvertFormatSpec> specs = engine::MediaConverter::allFormats();
    for (const auto& spec : specs) {
        if (spec.category == category) {
            m_formatCombo->addItem(spec.label, static_cast<int>(spec.format));
        }
    }
    m_formatCombo->blockSignals(false);

    rebuildQuickPresets(category);

    const engine::ConvertFormat defaultFmt = (category == engine::ConvertCategory::Video)
                                                 ? engine::ConvertFormat::Mp4H264
                                                 : engine::ConvertFormat::Mp3Audio;
    selectFormat(defaultFmt);
}

void ConvertDialog::rebuildQuickPresets(engine::ConvertCategory category) {
    for (auto* btn : m_presetButtons) {
        m_presetGroup->removeButton(btn);
        m_presetRow->removeWidget(btn);
        btn->deleteLater();
    }
    m_presetButtons.clear();

    while (QLayoutItem* item = m_presetRow->takeAt(0)) {
        delete item;
    }

    struct ChipDef {
        engine::ConvertFormat fmt;
        const char* title;
    };
    const QList<ChipDef> videoChips = {
        {engine::ConvertFormat::Mp4H264, "MP4 H.264"}, {engine::ConvertFormat::Mp4Hevc, "MP4 HEVC"},
        {engine::ConvertFormat::MkvCopy, "MKV Copy"},  {engine::ConvertFormat::WebmVp9, "WebM VP9"},
        {engine::ConvertFormat::MovProRes, "ProRes"},  {engine::ConvertFormat::GifAnim, "GIF"},
    };
    const QList<ChipDef> audioChips = {
        {engine::ConvertFormat::Mp3Audio, "MP3"},   {engine::ConvertFormat::AacAudio, "AAC / M4A"},
        {engine::ConvertFormat::FlacAudio, "FLAC"}, {engine::ConvertFormat::OpusAudio, "Opus"},
        {engine::ConvertFormat::OggVorbis, "OGG"},  {engine::ConvertFormat::WavAudio, "WAV"},
    };

    const QList<ChipDef>& chips =
        (category == engine::ConvertCategory::Video) ? videoChips : audioChips;

    for (const auto& chip : chips) {
        auto* btn = new QToolButton(this);
        btn->setObjectName(QStringLiteral("formatChip"));
        btn->setText(QString::fromLatin1(chip.title));
        btn->setCheckable(true);
        const auto fmt = chip.fmt;
        connect(btn, &QToolButton::clicked, this, [this, fmt]() { selectFormat(fmt); });
        m_presetGroup->addButton(btn, static_cast<int>(fmt));
        m_presetRow->addWidget(btn);
        m_presetButtons.append(btn);
    }
    m_presetRow->addStretch(1);
}

void ConvertDialog::selectFormat(engine::ConvertFormat format) {
    const int idx = m_formatCombo->findData(static_cast<int>(format));
    if (idx >= 0) {
        m_formatCombo->setCurrentIndex(idx);
    }
    for (auto* btn : m_presetButtons) {
        btn->setChecked(m_presetGroup->id(btn) == static_cast<int>(format));
    }
    updateDestinationExtension(format);
}

void ConvertDialog::updateDestinationExtension(engine::ConvertFormat format) {
    const QString currentDst = m_destEdit->text().trimmed();
    if (currentDst.isEmpty()) {
        return;
    }
    const auto spec = engine::MediaConverter::specFor(format);
    m_destEdit->setText(engine::MediaConverter::replaceExtension(currentDst, spec.extension));
}

engine::ConvertFormat ConvertDialog::currentFormat() const {
    return static_cast<engine::ConvertFormat>(m_formatCombo->currentData().toInt());
}

engine::ConvertQuality ConvertDialog::currentQuality() const {
    return static_cast<engine::ConvertQuality>(m_qualityCombo->currentData().toInt());
}

void ConvertDialog::onStartClicked() {
    const QString src = m_sourceEdit->text().trimmed();
    const QString dst = m_destEdit->text().trimmed();
    if (src.isEmpty() || dst.isEmpty()) {
        return;
    }
    m_progress->setValue(0);
    const double startSec = m_startSpin->value();
    const double endSec = m_endSpin->value();
    if (m_converter->start(src, dst, currentFormat(), currentQuality(), m_durationSeconds,
                           startSec > 0.0 ? startSec : -1.0, endSec > startSec ? endSec : -1.0)) {
        m_startBtn->setEnabled(false);
        m_cancelBtn->setEnabled(true);
    }
}

void ConvertDialog::onCancelClicked() {
    m_converter->cancel();
}

} // namespace memi::ui
