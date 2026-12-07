#pragma once

#include "settings/I18nManager.h"

#include <QDialog>

namespace memi::ui {

class AboutDialog final : public QDialog {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(AboutDialog)

  public:
    explicit AboutDialog(settings::I18nManager* i18n, QWidget* parent = nullptr);
};

} // namespace memi::ui
