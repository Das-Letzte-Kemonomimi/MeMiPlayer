#pragma once

#include "settings/I18nManager.h"

#include <QDialog>

namespace memi::ui {

class AboutDialog final : public QDialog {
    Q_OBJECT

  public:
    explicit AboutDialog(settings::I18nManager* i18n, QWidget* parent = nullptr);
};

} // namespace memi::ui
