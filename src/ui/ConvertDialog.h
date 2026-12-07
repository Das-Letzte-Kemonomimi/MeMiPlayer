#pragma once

#include "engine/MediaConverter.h"
#include "settings/I18nManager.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QDialog>
#include <QDoubleSpinBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QList>
#include <QProgressBar>
#include <QPushButton>
#include <QToolButton>

namespace memi::ui {

class ConvertDialog final : public QDialog {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(ConvertDialog)

  public:
    ConvertDialog(const QString& initialSource, double durationSeconds, settings::I18nManager* i18n,
                  QWidget* parent = nullptr, double initialStartSec = -1.0,
                  double initialEndSec = -1.0);

  private slots:
    void onStartClicked();
    void onCancelClicked();

  private:
    void setCategory(engine::ConvertCategory category);
    void rebuildQuickPresets(engine::ConvertCategory category);
    void selectFormat(engine::ConvertFormat format);
    void updateDestinationExtension(engine::ConvertFormat format);
    [[nodiscard]] engine::ConvertFormat currentFormat() const;
    [[nodiscard]] engine::ConvertQuality currentQuality() const;

    settings::I18nManager* m_i18n = nullptr;
    engine::MediaConverter* m_converter = nullptr;
    double m_durationSeconds = 0.0;
    engine::ConvertCategory m_category = engine::ConvertCategory::Video;

    QLineEdit* m_sourceEdit = nullptr;
    QLineEdit* m_destEdit = nullptr;
    QDoubleSpinBox* m_startSpin = nullptr;
    QDoubleSpinBox* m_endSpin = nullptr;
    QToolButton* m_videoTabBtn = nullptr;
    QToolButton* m_audioTabBtn = nullptr;
    QButtonGroup* m_presetGroup = nullptr;
    QHBoxLayout* m_presetRow = nullptr;
    QList<QToolButton*> m_presetButtons;
    QComboBox* m_formatCombo = nullptr;
    QComboBox* m_qualityCombo = nullptr;
    QProgressBar* m_progress = nullptr;
    QLabel* m_statusLabel = nullptr;
    QPushButton* m_startBtn = nullptr;
    QPushButton* m_cancelBtn = nullptr;
};

} // namespace memi::ui
