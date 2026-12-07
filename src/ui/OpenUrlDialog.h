#pragma once

#include "settings/I18nManager.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QLineEdit>

namespace memi::ui {

class OpenUrlDialog final : public QDialog {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(OpenUrlDialog)

  public:
    OpenUrlDialog(int initialMaxHeight, settings::I18nManager* i18n, QWidget* parent = nullptr);

    QString url() const;
    int maxHeight() const;
    bool enqueue() const;

  private:
    settings::I18nManager* m_i18n = nullptr;
    QLineEdit* m_urlEdit = nullptr;
    QComboBox* m_qualityCombo = nullptr;
    QCheckBox* m_enqueueCheck = nullptr;
};

} // namespace memi::ui
