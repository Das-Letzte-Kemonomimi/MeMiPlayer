#include "ui/VideoEffectsDialog.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QVBoxLayout>

namespace memi::ui {

VideoEffectsDialog::VideoEffectsDialog(const engine::VideoFilterSettings& initial,
                                       settings::I18nManager* i18n, QWidget* parent)
    : QDialog(parent), m_i18n(i18n) {
    setWindowTitle(m_i18n->trKey(QStringLiteral("dlg.video.title")));
    resize(420, 260);

    auto* root = new QVBoxLayout(this);
    auto* form = new QFormLayout();

    auto makeSliderRow = [this](int val, QSlider*& slider, QLabel*& valLbl) {
        auto* row = new QHBoxLayout();
        slider = new QSlider(Qt::Horizontal, this);
        slider->setRange(-100, 100);
        slider->setValue(val);
        valLbl = new QLabel(QString::number(val), this);
        valLbl->setMinimumWidth(36);
        valLbl->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        row->addWidget(slider, 1);
        row->addWidget(valLbl);
        return row;
    };

    form->addRow(m_i18n->trKey(QStringLiteral("dlg.video.brightness")),
                 makeSliderRow(initial.brightness, m_brightnessSlider, m_brightnessVal));
    form->addRow(m_i18n->trKey(QStringLiteral("dlg.video.contrast")),
                 makeSliderRow(initial.contrast, m_contrastSlider, m_contrastVal));
    form->addRow(m_i18n->trKey(QStringLiteral("dlg.video.saturation")),
                 makeSliderRow(initial.saturation, m_saturationSlider, m_saturationVal));

    m_deinterlaceCheck =
        new QCheckBox(m_i18n->trKey(QStringLiteral("dlg.video.deinterlace")), this);
    m_deinterlaceCheck->setChecked(initial.deinterlace);
    form->addRow(QString(), m_deinterlaceCheck);

    m_aspectCombo = new QComboBox(this);
    for (const auto ratio :
         {engine::AspectRatio::Auto, engine::AspectRatio::Ratio16_9, engine::AspectRatio::Ratio4_3,
          engine::AspectRatio::Ratio21_9, engine::AspectRatio::Ratio1_1}) {
        m_aspectCombo->addItem(engine::aspectRatioToString(ratio), static_cast<int>(ratio));
    }
    const int idx = m_aspectCombo->findData(static_cast<int>(initial.aspectRatio));
    m_aspectCombo->setCurrentIndex(idx >= 0 ? idx : 0);
    form->addRow(m_i18n->trKey(QStringLiteral("dlg.video.aspect")), m_aspectCombo);

    root->addLayout(form);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Reset | QDialogButtonBox::Close, this);
    buttons->button(QDialogButtonBox::Reset)
        ->setText(m_i18n->trKey(QStringLiteral("dlg.eq.reset")));
    buttons->button(QDialogButtonBox::Close)
        ->setText(m_i18n->trKey(QStringLiteral("common.close")));
    root->addWidget(buttons);

    auto bindSlider = [this](QSlider* s, QLabel* lbl) {
        connect(s, &QSlider::valueChanged, this, [this, lbl](int v) {
            lbl->setText(QString::number(v));
            emitUpdated();
        });
    };
    bindSlider(m_brightnessSlider, m_brightnessVal);
    bindSlider(m_contrastSlider, m_contrastVal);
    bindSlider(m_saturationSlider, m_saturationVal);
    connect(m_deinterlaceCheck, &QCheckBox::toggled, this, &VideoEffectsDialog::emitUpdated);
    connect(m_aspectCombo, &QComboBox::currentTextChanged, this, &VideoEffectsDialog::emitUpdated);

    connect(buttons->button(QDialogButtonBox::Reset), &QPushButton::clicked, this, [this]() {
        m_brightnessSlider->setValue(0);
        m_contrastSlider->setValue(0);
        m_saturationSlider->setValue(0);
        m_deinterlaceCheck->setChecked(false);
        m_aspectCombo->setCurrentIndex(0);
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::accept);
}

engine::VideoFilterSettings VideoEffectsDialog::filters() const {
    engine::VideoFilterSettings f;
    f.brightness = m_brightnessSlider->value();
    f.contrast = m_contrastSlider->value();
    f.saturation = m_saturationSlider->value();
    f.deinterlace = m_deinterlaceCheck->isChecked();
    f.aspectRatio = static_cast<engine::AspectRatio>(m_aspectCombo->currentData().toInt());
    return f;
}

void VideoEffectsDialog::emitUpdated() {
    emit filtersChanged(filters());
}

} // namespace memi::ui
