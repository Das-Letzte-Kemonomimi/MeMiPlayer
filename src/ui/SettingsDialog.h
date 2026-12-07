#pragma once

#include "settings/AppSettings.h"
#include "settings/AppUpdater.h"
#include "settings/I18nManager.h"
#include "settings/ShortcutManager.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QTabWidget>
#include <QTableWidget>
#include <QTextBrowser>

namespace memi::ui {

class SettingsDialog final : public QDialog {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(SettingsDialog)

  public:
    SettingsDialog(settings::AppSettings* appSettings, settings::ShortcutManager* shortcuts,
                   settings::I18nManager* i18n, QWidget* parent = nullptr,
                   settings::AppUpdater* updater = nullptr);

    void setCurrentTab(int index);

  signals:
    void settingsApplied();

  private:
    void populateShortcutsTable();
    void refreshUpdatesTab();
    void populateChangelog();
    void applyAndSave();

    settings::AppSettings* m_appSettings = nullptr;
    settings::ShortcutManager* m_shortcuts = nullptr;
    settings::I18nManager* m_i18n = nullptr;
    settings::AppUpdater* m_updater = nullptr;

    QTabWidget* m_tabs = nullptr;
    QComboBox* m_langCombo = nullptr;
    QComboBox* m_themeCombo = nullptr;
    QComboBox* m_iconStyleCombo = nullptr;
    QComboBox* m_hwdecCombo = nullptr;
    QCheckBox* m_resumeCheck = nullptr;
    QCheckBox* m_gaplessCheck = nullptr;
    QCheckBox* m_visualizerCheck = nullptr;
    QLineEdit* m_screenshotDirEdit = nullptr;
    QTableWidget* m_shortcutTable = nullptr;

    // Updates & Changelog tab
    QCheckBox* m_autoUpdateCheck = nullptr;
    QPushButton* m_checkUpdatesBtn = nullptr;
    QLabel* m_updateStatusLbl = nullptr;
    QFrame* m_updateCard = nullptr;
    QLabel* m_updateTitleLbl = nullptr;
    QLabel* m_updateNotesLbl = nullptr;
    QLabel* m_updateHintLbl = nullptr;
    QProgressBar* m_updateProgress = nullptr;
    QPushButton* m_installUpdateBtn = nullptr;
    QPushButton* m_restartBtn = nullptr;
    QPushButton* m_openReleaseBtn = nullptr;
    QPushButton* m_skipUpdateBtn = nullptr;
    QTextBrowser* m_changelogView = nullptr;
};

} // namespace memi::ui
