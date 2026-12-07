#include "ui/VideoEffectsDialog.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QPushButton>
#include <QVBoxLayout>

namespace memi::ui {

VideoEffectsDialog::VideoEffectsDialog(const engine::VideoFilterSettings& initial,
                                       settings::I18nManager* i18n, QWidget* parent)
    : QDialog(parent), m_i18n(i18n) {
    setWindowTitle(m_i18n->trKey(QStringLiteral("dlg.video.title")));
    resize(480, 380);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(14, 14, 14, 14);
    root->setSpacing(10);

    auto* card = new QFrame(this);
    card->setObjectName(QStringLiteral("glassCard"));
    card->setAttribute(Qt::WA_StyledBackground, true);
    auto* form = new QFormLayout(card);
    form->setContentsMargins(14, 14, 14, 14);
    form->setSpacing(10);

    auto makeSliderRow = [this](int minVal, int maxVal, int val, const QString& suffix,
                                QSlider*& slider, QLabel*& valLbl) {
        auto* row = new QHBoxLayout();
        slider = new QSlider(Qt::Horizontal, this);
        slider->setRange(minVal, maxVal);
        slider->setValue(val);
        valLbl = new QLabel(QString::number(val) + suffix, this);
        valLbl->setMinimumWidth(44);
        valLbl->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        row->addWidget(slider, 1);
        row->addWidget(valLbl);
        return row;
    };

    form->addRow(
        m_i18n->trKey(QStringLiteral("dlg.video.brightness")),
        makeSliderRow(-100, 100, initial.brightness, {}, m_brightnessSlider, m_brightnessVal));
    form->addRow(m_i18n->trKey(QStringLiteral("dlg.video.contrast")),
                 makeSliderRow(-100, 100, initial.contrast, {}, m_contrastSlider, m_contrastVal));
    form->addRow(
        m_i18n->trKey(QStringLiteral("dlg.video.saturation")),
        makeSliderRow(-100, 100, initial.saturation, {}, m_saturationSlider, m_saturationVal));
    form->addRow(
        m_i18n->trKey(QStringLiteral("dlg.video.zoom")),
        makeSliderRow(-50, 150, initial.zoomPercent, QStringLiteral("%"), m_zoomSlider, m_zoomVal));

    m_deinterlaceCheck =
        new QCheckBox(m_i18n->trKey(QStringLiteral("dlg.video.deinterlace")), card);
    m_deinterlaceCheck->setChecked(initial.deinterlace);
    form->addRow(QString(), m_deinterlaceCheck);

    m_aspectCombo = new QComboBox(card);
    for (const auto ratio :
         {engine::AspectRatio::Auto, engine::AspectRatio::Ratio16_9, engine::AspectRatio::Ratio4_3,
          engine::AspectRatio::Ratio21_9, engine::AspectRatio::Ratio1_1}) {
        m_aspectCombo->addItem(engine::aspectRatioToString(ratio), static_cast<int>(ratio));
    }
    const int idx = m_aspectCombo->findData(static_cast<int>(initial.aspectRatio));
    m_aspectCombo->setCurrentIndex(idx >= 0 ? idx : 0);
    form->addRow(m_i18n->trKey(QStringLiteral("dlg.video.aspect")), m_aspectCombo);

    m_rotationCombo = new QComboBox(card);
    for (int deg : {0, 90, 180, 270}) {
        m_rotationCombo->addItem(QStringLiteral("%1°").arg(deg), deg);
    }
    const int rIdx = m_rotationCombo->findData(initial.rotationDeg);
    m_rotationCombo->setCurrentIndex(rIdx >= 0 ? rIdx : 0);
    form->addRow(m_i18n->trKey(QStringLiteral("dlg.video.rotation")), m_rotationCombo);

    m_toneMappingCombo = new QComboBox(card);
    m_toneMappingCombo->addItem(QStringLiteral("Auto"),
                                static_cast<int>(engine::ToneMappingMode::Auto));
    m_toneMappingCombo->addItem(QStringLiteral("BT.2390 (PQ HDR → SDR)"),
                                static_cast<int>(engine::ToneMappingMode::Bt2390));
    m_toneMappingCombo->addItem(QStringLiteral("Hable (Filmic)"),
                                static_cast<int>(engine::ToneMappingMode::Hable));
    m_toneMappingCombo->addItem(QStringLiteral("Reinhard"),
                                static_cast<int>(engine::ToneMappingMode::Reinhard));
    m_toneMappingCombo->addItem(QStringLiteral("Clip"),
                                static_cast<int>(engine::ToneMappingMode::Clip));
    const int tmIdx = m_toneMappingCombo->findData(static_cast<int>(initial.toneMapping));
    m_toneMappingCombo->setCurrentIndex(tmIdx >= 0 ? tmIdx : 0);
    form->addRow(m_i18n->trKey(QStringLiteral("dlg.video.tone_mapping")), m_toneMappingCombo);

    root->addWidget(card);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Reset | QDialogButtonBox::Close, this);
    buttons->button(QDialogButtonBox::Reset)
        ->setText(m_i18n->trKey(QStringLiteral("dlg.eq.reset")));
    buttons->button(QDialogButtonBox::Close)
        ->setText(m_i18n->trKey(QStringLiteral("common.close")));
    root->addWidget(buttons);

    auto bindSlider = [this](QSlider* s, QLabel* lbl, const QString& suffix) {
        connect(s, &QSlider::valueChanged, this, [this, lbl, suffix](int v) {
            lbl->setText(QString::number(v) + suffix);
            emitUpdated();
        });
    };
    bindSlider(m_brightnessSlider, m_brightnessVal, {});
    bindSlider(m_contrastSlider, m_contrastVal, {});
    bindSlider(m_saturationSlider, m_saturationVal, {});
    bindSlider(m_zoomSlider, m_zoomVal, QStringLiteral("%"));
    connect(m_deinterlaceCheck, &QCheckBox::toggled, this, &VideoEffectsDialog::emitUpdated);
    connect(m_aspectCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            &VideoEffectsDialog::emitUpdated);
    connect(m_rotationCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            &VideoEffectsDialog::emitUpdated);
    connect(m_toneMappingCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            &VideoEffectsDialog::emitUpdated);

    connect(buttons->button(QDialogButtonBox::Reset), &QPushButton::clicked, this, [this]() {
        m_brightnessSlider->setValue(0);
        m_contrastSlider->setValue(0);
        m_saturationSlider->setValue(0);
        m_zoomSlider->setValue(0);
        m_deinterlaceCheck->setChecked(false);
        m_aspectCombo->setCurrentIndex(0);
        m_rotationCombo->setCurrentIndex(0);
        m_toneMappingCombo->setCurrentIndex(0);
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::accept);
}

engine::VideoFilterSettings VideoEffectsDialog::filters() const {
    engine::VideoFilterSettings f;
    f.brightness = m_brightnessSlider->value();
    f.contrast = m_contrastSlider->value();
    f.saturation = m_saturationSlider->value();
    f.zoomPercent = m_zoomSlider->value();
    f.deinterlace = m_deinterlaceCheck->isChecked();
    f.aspectRatio = static_cast<engine::AspectRatio>(m_aspectCombo->currentData().toInt());
    f.rotationDeg = m_rotationCombo->currentData().toInt();
    f.toneMapping = static_cast<engine::ToneMappingMode>(m_toneMappingCombo->currentData().toInt());
    return f;
}

void VideoEffectsDialog::emitUpdated() {
    emit filtersChanged(filters());
}

} // namespace memi::ui
