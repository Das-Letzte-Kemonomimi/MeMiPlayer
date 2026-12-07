#pragma once

#include "engine/IPlayerEngine.h"
#include "settings/I18nManager.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QLabel>
#include <QSlider>

namespace memi::ui {

class VideoEffectsDialog final : public QDialog {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(VideoEffectsDialog)

  public:
    VideoEffectsDialog(const engine::VideoFilterSettings& initial, settings::I18nManager* i18n,
                       QWidget* parent = nullptr);

    [[nodiscard]] engine::VideoFilterSettings filters() const;

  signals:
    void filtersChanged(const memi::engine::VideoFilterSettings& filters);

  private:
    void emitUpdated();

    settings::I18nManager* m_i18n = nullptr;
    QSlider* m_brightnessSlider = nullptr;
    QSlider* m_contrastSlider = nullptr;
    QSlider* m_saturationSlider = nullptr;
    QSlider* m_zoomSlider = nullptr;
    QLabel* m_brightnessVal = nullptr;
    QLabel* m_contrastVal = nullptr;
    QLabel* m_saturationVal = nullptr;
    QLabel* m_zoomVal = nullptr;
    QCheckBox* m_deinterlaceCheck = nullptr;
    QComboBox* m_aspectCombo = nullptr;
    QComboBox* m_rotationCombo = nullptr;
    QComboBox* m_toneMappingCombo = nullptr;
};

} // namespace memi::ui
