#include "ui/EqualizerDialog.h"

#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QPushButton>
#include <QVBoxLayout>

namespace memi::ui {

namespace {
constexpr std::array<const char*, 10> kBandNames{"31", "62", "125", "250", "500",
                                                 "1k", "2k", "4k",  "8k",  "16k"};
} // namespace

EqualizerDialog::EqualizerDialog(const engine::AudioEqualizerSettings& initial,
                                 settings::I18nManager* i18n, QWidget* parent)
    : QDialog(parent), m_i18n(i18n) {
    setWindowTitle(m_i18n->trKey(QStringLiteral("dlg.eq.title")));
    resize(560, 320);

    auto* root = new QVBoxLayout(this);

    auto* topRow = new QHBoxLayout();
    m_enableCheck = new QCheckBox(m_i18n->trKey(QStringLiteral("dlg.eq.enable")), this);
    m_enableCheck->setChecked(initial.enabled);
    m_normalizeCheck = new QCheckBox(m_i18n->trKey(QStringLiteral("dlg.eq.normalize")), this);
    m_normalizeCheck->setChecked(initial.normalize);
    topRow->addWidget(m_enableCheck);
    topRow->addWidget(m_normalizeCheck);
    root->addLayout(topRow);

    auto* presetRow = new QHBoxLayout();
    presetRow->addWidget(new QLabel(m_i18n->trKey(QStringLiteral("dlg.eq.preset")), this));
    m_presetCombo = new QComboBox(this);
    m_presetCombo->addItems({QStringLiteral("Custom / Flat"), QStringLiteral("Bass Boost"),
                             QStringLiteral("Rock"), QStringLiteral("Pop"), QStringLiteral("Jazz"),
                             QStringLiteral("Vocal")});
    auto* resetBtn = new QPushButton(m_i18n->trKey(QStringLiteral("dlg.eq.reset")), this);
    presetRow->addWidget(m_presetCombo, 1);
    presetRow->addWidget(resetBtn);
    root->addLayout(presetRow);

    auto* bandsRow = new QHBoxLayout();
    for (size_t i = 0; i < 10; ++i) {
        auto* col = new QVBoxLayout();
        m_dbLabels[i] =
            new QLabel(QStringLiteral("%1").arg(initial.bandGainsDb[i], 0, 'f', 0), this);
        m_dbLabels[i]->setAlignment(Qt::AlignCenter);

        m_sliders[i] = new QSlider(Qt::Vertical, this);
        m_sliders[i]->setRange(-120, 120);
        m_sliders[i]->setValue(static_cast<int>(initial.bandGainsDb[i] * 10.0));

        auto* freqLbl = new QLabel(QString::fromLatin1(kBandNames[i]), this);
        freqLbl->setAlignment(Qt::AlignCenter);

        col->addWidget(m_dbLabels[i]);
        col->addWidget(m_sliders[i], 1, Qt::AlignHCenter);
        col->addWidget(freqLbl);
        bandsRow->addLayout(col);

        connect(m_sliders[i], &QSlider::valueChanged, this, [this, i](int val) {
            m_dbLabels[i]->setText(QStringLiteral("%1").arg(val / 10.0, 0, 'f', 1));
            emitUpdated();
        });
    }
    root->addLayout(bandsRow, 1);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    buttons->button(QDialogButtonBox::Close)
        ->setText(m_i18n->trKey(QStringLiteral("common.close")));
    root->addWidget(buttons);

    connect(m_enableCheck, &QCheckBox::toggled, this, &EqualizerDialog::emitUpdated);
    connect(m_normalizeCheck, &QCheckBox::toggled, this, &EqualizerDialog::emitUpdated);
    connect(m_presetCombo, QOverload<int>::of(&QComboBox::activated), this,
            &EqualizerDialog::applyPreset);
    connect(resetBtn, &QPushButton::clicked, this, [this]() {
        m_presetCombo->setCurrentIndex(0);
        applyPreset(0);
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::accept);
}

engine::AudioEqualizerSettings EqualizerDialog::settings() const {
    engine::AudioEqualizerSettings s;
    s.enabled = m_enableCheck->isChecked();
    s.normalize = m_normalizeCheck->isChecked();
    for (size_t i = 0; i < 10; ++i) {
        s.bandGainsDb[i] = m_sliders[i]->value() / 10.0;
    }
    return s;
}

void EqualizerDialog::applyPreset(int index) {
    static constexpr std::array<std::array<double, 10>, 6> presets{{
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0},    // Flat
        {7, 6, 4, 2, 0, 0, 0, 0, 1, 2},    // Bass Boost
        {5, 4, 2, -1, -1, 1, 3, 4, 5, 5},  // Rock
        {-1, 2, 4, 5, 3, 0, -1, 1, 3, 4},  // Pop
        {4, 3, 1, 2, -1, -1, 1, 2, 3, 4},  // Jazz
        {-3, -2, 0, 3, 5, 5, 3, 1, 0, -2}, // Vocal
    }};

    if (index < 0 || index >= static_cast<int>(presets.size())) {
        return;
    }
    const auto& p = presets[static_cast<size_t>(index)];
    for (size_t i = 0; i < 10; ++i) {
        m_sliders[i]->blockSignals(true);
        m_sliders[i]->setValue(static_cast<int>(p[i] * 10.0));
        m_sliders[i]->blockSignals(false);
        m_dbLabels[i]->setText(QStringLiteral("%1").arg(p[i], 0, 'f', 1));
    }
    if (index > 0 && !m_enableCheck->isChecked()) {
        m_enableCheck->setChecked(true);
    } else {
        emitUpdated();
    }
}

void EqualizerDialog::emitUpdated() {
    emit settingsChanged(settings());
}

} // namespace memi::ui
