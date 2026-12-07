#pragma once

#include "engine/IPlayerEngine.h"
#include "settings/I18nManager.h"

#include <QCheckBox>
#include <QDialog>
#include <QDoubleSpinBox>
#include <QFontComboBox>
#include <QPushButton>
#include <QSpinBox>

namespace memi::ui {

class SubtitleSettingsDialog final : public QDialog {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(SubtitleSettingsDialog)

  public:
    SubtitleSettingsDialog(const engine::SubtitleSettings& initial, double initialAudioDelaySec,
                           settings::I18nManager* i18n, QWidget* parent = nullptr);

    engine::SubtitleSettings subtitleSettings() const;
    double audioDelaySeconds() const;

  signals:
    void subtitleSettingsChanged(const memi::engine::SubtitleSettings& subs);
    void audioDelayChanged(double seconds);

  private:
    void emitUpdated();

    settings::I18nManager* m_i18n = nullptr;
    QCheckBox* m_visibleCheck = nullptr;
    QSpinBox* m_fontSizeSpin = nullptr;
    QFontComboBox* m_fontCombo = nullptr;
    QPushButton* m_colorBtn = nullptr;
    QDoubleSpinBox* m_subDelaySpin = nullptr;
    QDoubleSpinBox* m_audioDelaySpin = nullptr;
    QString m_colorHex;
};

} // namespace memi::ui
