#pragma once

#include "settings/I18nManager.h"

#include <QDialog>
#include <QString>

namespace memi::ui {

class AboutDialog final : public QDialog {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(AboutDialog)

  public:
    explicit AboutDialog(
        settings::I18nManager* i18n, QWidget* parent = nullptr,
        const QString& iconPath = QStringLiteral(":/icons/memiplayer_lineout.svg"));
};

} // namespace memi::ui
