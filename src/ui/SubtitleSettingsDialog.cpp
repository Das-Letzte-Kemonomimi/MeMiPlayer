#include "ui/SubtitleSettingsDialog.h"

#include <QColorDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QVBoxLayout>

namespace memi::ui {

SubtitleSettingsDialog::SubtitleSettingsDialog(const engine::SubtitleSettings& initial,
                                               double initialAudioDelaySec,
                                               settings::I18nManager* i18n, QWidget* parent)
    : QDialog(parent), m_i18n(i18n), m_colorHex(initial.color) {
    setWindowTitle(m_i18n->trKey(QStringLiteral("dlg.sub.title")));
    resize(420, 280);

    auto* root = new QVBoxLayout(this);
    auto* form = new QFormLayout();

    m_visibleCheck = new QCheckBox(m_i18n->trKey(QStringLiteral("dlg.sub.visible")), this);
    m_visibleCheck->setChecked(initial.visible);
    form->addRow(QString(), m_visibleCheck);

    m_fontSizeSpin = new QSpinBox(this);
    m_fontSizeSpin->setRange(14, 120);
    m_fontSizeSpin->setValue(initial.fontSize);
    form->addRow(m_i18n->trKey(QStringLiteral("dlg.sub.size")), m_fontSizeSpin);

    m_fontCombo = new QFontComboBox(this);
    m_fontCombo->setCurrentFont(QFont(initial.fontFamily));
    form->addRow(m_i18n->trKey(QStringLiteral("dlg.sub.font")), m_fontCombo);

    m_colorBtn = new QPushButton(m_i18n->trKey(QStringLiteral("dlg.sub.pick_color")), this);
    m_colorBtn->setStyleSheet(QStringLiteral("background-color: %1; color: #000;").arg(m_colorHex));
    form->addRow(m_i18n->trKey(QStringLiteral("dlg.sub.color")), m_colorBtn);

    m_subDelaySpin = new QDoubleSpinBox(this);
    m_subDelaySpin->setRange(-30.0, 30.0);
    m_subDelaySpin->setSingleStep(0.1);
    m_subDelaySpin->setDecimals(2);
    m_subDelaySpin->setValue(initial.delaySeconds);
    form->addRow(m_i18n->trKey(QStringLiteral("dlg.sub.delay")), m_subDelaySpin);

    m_audioDelaySpin = new QDoubleSpinBox(this);
    m_audioDelaySpin->setRange(-10.0, 10.0);
    m_audioDelaySpin->setSingleStep(0.05);
    m_audioDelaySpin->setDecimals(2);
    m_audioDelaySpin->setValue(initialAudioDelaySec);
    form->addRow(m_i18n->trKey(QStringLiteral("dlg.sub.audio_delay")), m_audioDelaySpin);

    root->addLayout(form);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    buttons->button(QDialogButtonBox::Close)
        ->setText(m_i18n->trKey(QStringLiteral("common.close")));
    root->addWidget(buttons);

    connect(m_visibleCheck, &QCheckBox::toggled, this, &SubtitleSettingsDialog::emitUpdated);
    connect(m_fontSizeSpin, QOverload<int>::of(&QSpinBox::valueChanged), this,
            &SubtitleSettingsDialog::emitUpdated);
    connect(m_fontCombo, &QFontComboBox::currentFontChanged, this,
            &SubtitleSettingsDialog::emitUpdated);
    connect(m_subDelaySpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
            &SubtitleSettingsDialog::emitUpdated);
    connect(m_audioDelaySpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
            [this](double val) { emit audioDelayChanged(val); });

    connect(m_colorBtn, &QPushButton::clicked, this, [this]() {
        const QColor picked = QColorDialog::getColor(QColor(m_colorHex), this);
        if (picked.isValid()) {
            m_colorHex = picked.name(QColor::HexRgb);
            m_colorBtn->setStyleSheet(
                QStringLiteral("background-color: %1; color: #000;").arg(m_colorHex));
            emitUpdated();
        }
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::accept);
}

engine::SubtitleSettings SubtitleSettingsDialog::subtitleSettings() const {
    engine::SubtitleSettings s;
    s.visible = m_visibleCheck->isChecked();
    s.fontSize = m_fontSizeSpin->value();
    s.fontFamily = m_fontCombo->currentFont().family();
    s.color = m_colorHex;
    s.delaySeconds = m_subDelaySpin->value();
    return s;
}

double SubtitleSettingsDialog::audioDelaySeconds() const {
    return m_audioDelaySpin->value();
}

void SubtitleSettingsDialog::emitUpdated() {
    emit subtitleSettingsChanged(subtitleSettings());
}

} // namespace memi::ui
