#pragma once

#include "settings/AppSettings.h"
#include "settings/I18nManager.h"
#include "settings/ShortcutManager.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QLineEdit>
#include <QTableWidget>

namespace memi::ui {

class SettingsDialog final : public QDialog {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(SettingsDialog)

  public:
    SettingsDialog(settings::AppSettings* appSettings, settings::ShortcutManager* shortcuts,
                   settings::I18nManager* i18n, QWidget* parent = nullptr);

  signals:
    void settingsApplied();

  private:
    void populateShortcutsTable();
    void applyAndSave();

    settings::AppSettings* m_appSettings = nullptr;
    settings::ShortcutManager* m_shortcuts = nullptr;
    settings::I18nManager* m_i18n = nullptr;

    QComboBox* m_langCombo = nullptr;
    QComboBox* m_themeCombo = nullptr;
    QComboBox* m_hwdecCombo = nullptr;
    QCheckBox* m_resumeCheck = nullptr;
    QCheckBox* m_visualizerCheck = nullptr;
    QLineEdit* m_screenshotDirEdit = nullptr;
    QTableWidget* m_shortcutTable = nullptr;
};

} // namespace memi::ui
