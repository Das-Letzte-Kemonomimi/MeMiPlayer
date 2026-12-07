#pragma once

#include "engine/IPlayerEngine.h"
#include "settings/I18nManager.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QLabel>
#include <QSlider>
#include <array>

namespace memi::ui {

class EqualizerDialog final : public QDialog {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(EqualizerDialog)

  public:
    EqualizerDialog(const engine::AudioEqualizerSettings& initial, settings::I18nManager* i18n,
                    QWidget* parent = nullptr);

    [[nodiscard]] engine::AudioEqualizerSettings settings() const;

  signals:
    void settingsChanged(const memi::engine::AudioEqualizerSettings& settings);

  private:
    void applyPreset(int index);
    void emitUpdated();

    settings::I18nManager* m_i18n = nullptr;
    QCheckBox* m_enableCheck = nullptr;
    QComboBox* m_normCombo = nullptr;
    QComboBox* m_replayGainCombo = nullptr;
    QCheckBox* m_compressorCheck = nullptr;
    QSlider* m_compressorSlider = nullptr;
    QLabel* m_compressorValLbl = nullptr;
    QComboBox* m_presetCombo = nullptr;
    std::array<QSlider*, 10> m_sliders{};
    std::array<QLabel*, 10> m_dbLabels{};
};

} // namespace memi::ui
