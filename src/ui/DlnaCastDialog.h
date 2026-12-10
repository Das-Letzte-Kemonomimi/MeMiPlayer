#pragma once

#include "ui/DlnaCastController.h"

#include <QDialog>

class QLabel;
class QListWidget;
class QPushButton;

namespace memi::ui {

class DlnaCastDialog final : public QDialog {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(DlnaCastDialog)

  public:
    DlnaCastDialog(DlnaCastController* controller, QString mediaSource, settings::I18nManager* i18n,
                   QWidget* parent = nullptr);

  private:
    void refreshRenderers();
    void castSelected();

    DlnaCastController* m_controller = nullptr;
    QString m_mediaSource;
    settings::I18nManager* m_i18n = nullptr;
    QListWidget* m_rendererList = nullptr;
    QLabel* m_statusLabel = nullptr;
    QPushButton* m_castButton = nullptr;
};

} // namespace memi::ui
