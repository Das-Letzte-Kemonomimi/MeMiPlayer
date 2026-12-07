#pragma once

#include "engine/MediaConverter.h"
#include "settings/I18nManager.h"

#include <QComboBox>
#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>

namespace memi::ui {

class ConvertDialog final : public QDialog {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(ConvertDialog)

  public:
    ConvertDialog(const QString& initialSource, double durationSeconds, settings::I18nManager* i18n,
                  QWidget* parent = nullptr);

  private slots:
    void onStartClicked();
    void onCancelClicked();

  private:
    settings::I18nManager* m_i18n = nullptr;
    engine::MediaConverter* m_converter = nullptr;
    double m_durationSeconds = 0.0;

    QLineEdit* m_sourceEdit = nullptr;
    QLineEdit* m_destEdit = nullptr;
    QComboBox* m_formatCombo = nullptr;
    QProgressBar* m_progress = nullptr;
    QLabel* m_statusLabel = nullptr;
    QPushButton* m_startBtn = nullptr;
    QPushButton* m_cancelBtn = nullptr;
};

} // namespace memi::ui
