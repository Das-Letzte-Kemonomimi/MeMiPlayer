#pragma once

#include "settings/AppSettings.h"
#include "settings/AppUpdater.h"
#include "settings/I18nManager.h"
#include "settings/ShortcutManager.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QList>
#include <QProgressBar>
#include <QPushButton>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTextBrowser>

namespace memi::ui {

class SettingsDialog final : public QDialog {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(SettingsDialog)

  public:
    enum Section {
        GeneralSection = 0,
        AppearanceSection,
        PlaybackSection,
        ServicesSection,
        ShortcutsSection,
        UpdatesSection,
        AboutSection,
    };

    SettingsDialog(settings::AppSettings* appSettings, settings::ShortcutManager* shortcuts,
                   settings::I18nManager* i18n, QWidget* parent = nullptr,
                   settings::AppUpdater* updater = nullptr);

    void setCurrentTab(int index);

  signals:
    void settingsApplied();
    void formatsRequested();

  protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

  private:
    QWidget* buildHeaderBar();
    QWidget* buildSidebar();
    QWidget* buildGeneralPage();
    QWidget* buildAppearancePage();
    QWidget* buildPlaybackPage();
    QWidget* buildServicesPage();
    QWidget* buildShortcutsPage();
    QWidget* buildUpdatesPage();
    QWidget* buildAboutPage();

    void selectThemePreset(settings::ThemePreset preset, bool livePreview);
    void selectIconStyle(settings::AppIconStyle style);
    void selectLayoutMode(settings::UiLayoutMode mode);
    void refreshSelectionCards();

    void populateShortcutsTable();
    void refreshUpdatesTab();
    void populateChangelog();
    void renderChangelogPage();
    void applyAndSave();

    settings::AppSettings* m_appSettings = nullptr;
    settings::ShortcutManager* m_shortcuts = nullptr;
    settings::I18nManager* m_i18n = nullptr;
    settings::AppUpdater* m_updater = nullptr;

    settings::ThemePreset m_initialPreset = settings::ThemePreset::CyberKitsune;
    settings::ThemePreset m_selectedPreset = settings::ThemePreset::CyberKitsune;
    settings::AppIconStyle m_selectedIconStyle = settings::AppIconStyle::LineArt;
    settings::UiLayoutMode m_selectedLayoutMode = settings::UiLayoutMode::Wide;

    QButtonGroup* m_navGroup = nullptr;
    QStackedWidget* m_stack = nullptr;

    // General & Playback controls
    QComboBox* m_langCombo = nullptr;
    QComboBox* m_hwdecCombo = nullptr;
    QComboBox* m_volumeOsdPositionCombo = nullptr;
    QCheckBox* m_resumeCheck = nullptr;
    QCheckBox* m_gaplessCheck = nullptr;
    QCheckBox* m_rememberTracksCheck = nullptr;
    QCheckBox* m_visualizerCheck = nullptr;
    QLineEdit* m_screenshotDirEdit = nullptr;
    QLineEdit* m_jellyfinUrlEdit = nullptr;
    QLineEdit* m_navidromeUrlEdit = nullptr;
    QTableWidget* m_shortcutTable = nullptr;

    struct ThemeCardWidgets {
        settings::ThemePreset preset = settings::ThemePreset::CyberKitsune;
        QFrame* frame = nullptr;
        QLabel* badge = nullptr;
    };
    struct IconCardWidgets {
        settings::AppIconStyle style = settings::AppIconStyle::LineArt;
        QFrame* frame = nullptr;
        QLabel* badge = nullptr;
    };
    struct LayoutCardWidgets {
        settings::UiLayoutMode mode = settings::UiLayoutMode::Wide;
        QFrame* frame = nullptr;
        QLabel* badge = nullptr;
    };

    QList<ThemeCardWidgets> m_themeCards;
    QList<IconCardWidgets> m_iconCards;
    QList<LayoutCardWidgets> m_layoutCards;

    // Updates & Changelog page
    QCheckBox* m_autoUpdateCheck = nullptr;
    QLabel* m_autoUpdateDescLbl = nullptr;
    QPushButton* m_checkUpdatesBtn = nullptr;
    QPushButton* m_updatesNavBtn = nullptr;
    QFrame* m_updateOkCard = nullptr;
    QLabel* m_updateOkLbl = nullptr;
    QLabel* m_updateStatusLbl = nullptr;
    QLabel* m_updateStatusIcon = nullptr;
    QFrame* m_updateErrCard = nullptr;
    QFrame* m_updateCard = nullptr;
    QLabel* m_updateTitleLbl = nullptr;
    QLabel* m_updateNotesLbl = nullptr;
    QLabel* m_updateHintLbl = nullptr;
    QProgressBar* m_updateProgress = nullptr;
    QPushButton* m_installUpdateBtn = nullptr;
    QPushButton* m_restartBtn = nullptr;
    QPushButton* m_openReleaseBtn = nullptr;
    QPushButton* m_skipUpdateBtn = nullptr;
    QLabel* m_latestReleaseLbl = nullptr;
    QLabel* m_changelogCountLbl = nullptr;
    QLabel* m_changelogPageLbl = nullptr;
    QPushButton* m_changelogPrevBtn = nullptr;
    QPushButton* m_changelogNextBtn = nullptr;
    QButtonGroup* m_changelogPageSizeGroup = nullptr;
    QTextBrowser* m_changelogView = nullptr;
    QList<settings::ChangelogEntryView> m_changelogEntries;
    int m_changelogPage = 0;
    int m_changelogPageSize = 5;
};

} // namespace memi::ui
