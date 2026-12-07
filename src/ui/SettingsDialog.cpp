#include "ui/SettingsDialog.h"

#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeySequenceEdit>
#include <QUrl>
#include <QVBoxLayout>

namespace memi::ui {

namespace {

QString channelDisplayName(settings::UpdateChannel ch, settings::I18nManager* i18n) {
    return (ch == settings::UpdateChannel::Dev)
               ? i18n->trKey(QStringLiteral("updates.channel_dev"))
               : i18n->trKey(QStringLiteral("updates.channel_stable"));
}

QString installKindDisplayName(settings::InstallKind kind, settings::I18nManager* i18n) {
    switch (kind) {
    case settings::InstallKind::AppImageManaged:
        return i18n->trKey(QStringLiteral("updates.kind_managed"));
    case settings::InstallKind::AppImageOther:
        return i18n->trKey(QStringLiteral("updates.kind_other"));
    case settings::InstallKind::System:
        return i18n->trKey(QStringLiteral("updates.kind_system"));
    case settings::InstallKind::DevRun:
        return i18n->trKey(QStringLiteral("updates.kind_dev_run"));
    }
    return {};
}

} // namespace

SettingsDialog::SettingsDialog(settings::AppSettings* appSettings,
                               settings::ShortcutManager* shortcuts, settings::I18nManager* i18n,
                               QWidget* parent, settings::AppUpdater* updater)
    : QDialog(parent), m_appSettings(appSettings), m_shortcuts(shortcuts), m_i18n(i18n),
      m_updater(updater ? updater : new settings::AppUpdater(appSettings, this)) {
    setWindowTitle(m_i18n->trKey(QStringLiteral("dlg.settings.title")));
    resize(640, 520);

    auto* root = new QVBoxLayout(this);
    m_tabs = new QTabWidget(this);

    // Tab 1: General & Engine
    auto* genPage = new QWidget(this);
    auto* form = new QFormLayout(genPage);
    form->setContentsMargins(16, 16, 16, 16);
    form->setSpacing(10);

    m_langCombo = new QComboBox(genPage);
    m_langCombo->addItem(QStringLiteral("Polski"), static_cast<int>(settings::AppLanguage::Polish));
    m_langCombo->addItem(QStringLiteral("English"),
                         static_cast<int>(settings::AppLanguage::English));
    m_langCombo->setCurrentIndex(m_appSettings->language() == settings::AppLanguage::English ? 1
                                                                                             : 0);
    form->addRow(m_i18n->trKey(QStringLiteral("dlg.settings.lang")), m_langCombo);

    m_themeCombo = new QComboBox(genPage);
    m_themeCombo->addItem(m_i18n->trKey(QStringLiteral("action.theme_dark")),
                          static_cast<int>(settings::ThemeMode::Dark));
    m_themeCombo->addItem(m_i18n->trKey(QStringLiteral("action.theme_light")),
                          static_cast<int>(settings::ThemeMode::Light));
    m_themeCombo->setCurrentIndex(m_appSettings->theme() == settings::ThemeMode::Light ? 1 : 0);
    form->addRow(m_i18n->trKey(QStringLiteral("dlg.settings.theme")), m_themeCombo);

    m_iconStyleCombo = new QComboBox(genPage);
    m_iconStyleCombo->setIconSize(QSize(20, 20));
    m_iconStyleCombo->addItem(
        QIcon(settings::AppSettings::iconResourcePath(settings::AppIconStyle::LineArt)),
        m_i18n->trKey(QStringLiteral("icon.style.lineout")),
        static_cast<int>(settings::AppIconStyle::LineArt));
    m_iconStyleCombo->addItem(
        QIcon(settings::AppSettings::iconResourcePath(settings::AppIconStyle::NeonGlow)),
        m_i18n->trKey(QStringLiteral("icon.style.glow")),
        static_cast<int>(settings::AppIconStyle::NeonGlow));
    m_iconStyleCombo->setCurrentIndex(
        m_appSettings->iconStyle() == settings::AppIconStyle::NeonGlow ? 1 : 0);
    form->addRow(m_i18n->trKey(QStringLiteral("dlg.settings.icon_style")), m_iconStyleCombo);

    m_hwdecCombo = new QComboBox(genPage);
    m_hwdecCombo->addItem(QStringLiteral("Auto (DXVA2 / D3D11VA / VAAPI / VideoToolbox)"),
                          static_cast<int>(engine::HwAccelMode::Auto));
    m_hwdecCombo->addItem(QStringLiteral("Disabled (Software)"),
                          static_cast<int>(engine::HwAccelMode::Disabled));
    m_hwdecCombo->addItem(QStringLiteral("VAAPI (Linux)"),
                          static_cast<int>(engine::HwAccelMode::Vaapi));
    m_hwdecCombo->addItem(QStringLiteral("VDPAU (Linux)"),
                          static_cast<int>(engine::HwAccelMode::Vdpau));
    m_hwdecCombo->addItem(QStringLiteral("D3D11VA (Windows)"),
                          static_cast<int>(engine::HwAccelMode::D3d11va));
    m_hwdecCombo->addItem(QStringLiteral("DXVA2 (Windows)"),
                          static_cast<int>(engine::HwAccelMode::Dxva2));
    m_hwdecCombo->addItem(QStringLiteral("VideoToolbox (macOS)"),
                          static_cast<int>(engine::HwAccelMode::VideoToolbox));
    m_hwdecCombo->addItem(QStringLiteral("NVDEC (NVIDIA)"),
                          static_cast<int>(engine::HwAccelMode::Nvdec));
    const int hwIdx = m_hwdecCombo->findData(static_cast<int>(m_appSettings->hwAccelMode()));
    m_hwdecCombo->setCurrentIndex(hwIdx >= 0 ? hwIdx : 0);
    form->addRow(m_i18n->trKey(QStringLiteral("dlg.settings.hwdec")), m_hwdecCombo);

    m_resumeCheck = new QCheckBox(m_i18n->trKey(QStringLiteral("dlg.settings.resume")), genPage);
    m_resumeCheck->setChecked(m_appSettings->resumePlaybackEnabled());
    form->addRow(QString(), m_resumeCheck);

    m_gaplessCheck = new QCheckBox(m_i18n->trKey(QStringLiteral("dlg.settings.gapless")), genPage);
    m_gaplessCheck->setChecked(m_appSettings->gaplessPlaybackEnabled());
    form->addRow(QString(), m_gaplessCheck);

    m_visualizerCheck =
        new QCheckBox(m_i18n->trKey(QStringLiteral("dlg.settings.visualizer")), genPage);
    m_visualizerCheck->setChecked(m_appSettings->audioVisualizerEnabled());
    form->addRow(QString(), m_visualizerCheck);

    auto* ssRow = new QHBoxLayout();
    m_screenshotDirEdit = new QLineEdit(m_appSettings->screenshotDirectory(), genPage);
    auto* ssBrowse = new QPushButton(m_i18n->trKey(QStringLiteral("common.browse")), genPage);
    ssRow->addWidget(m_screenshotDirEdit, 1);
    ssRow->addWidget(ssBrowse);
    form->addRow(m_i18n->trKey(QStringLiteral("dlg.settings.screenshots")), ssRow);

    m_tabs->addTab(genPage, m_i18n->trKey(QStringLiteral("dlg.settings.general")));

    // Tab 2: Shortcuts
    auto* scPage = new QWidget(this);
    auto* scLay = new QVBoxLayout(scPage);
    scLay->setContentsMargins(12, 12, 12, 12);
    m_shortcutTable = new QTableWidget(scPage);
    m_shortcutTable->setColumnCount(2);
    m_shortcutTable->setHorizontalHeaderLabels(
        {QStringLiteral("Action"), QStringLiteral("Shortcut")});
    m_shortcutTable->horizontalHeader()->setStretchLastSection(true);
    m_shortcutTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_shortcutTable->verticalHeader()->setVisible(false);
    scLay->addWidget(m_shortcutTable, 1);

    auto* resetScBtn =
        new QPushButton(m_i18n->trKey(QStringLiteral("dlg.settings.reset_shortcuts")), scPage);
    scLay->addWidget(resetScBtn, 0, Qt::AlignRight);
    m_tabs->addTab(scPage, m_i18n->trKey(QStringLiteral("dlg.settings.shortcuts")));

    populateShortcutsTable();

    // Tab 3: Updates & Changelog (Auralune parity)
    auto* updPage = new QWidget(this);
    auto* updLay = new QVBoxLayout(updPage);
    updLay->setContentsMargins(14, 14, 14, 14);
    updLay->setSpacing(10);

    const settings::BuildInfo build = m_updater->buildInfo();

    auto* buildCard = new QFrame(updPage);
    buildCard->setObjectName(QStringLiteral("glassCard"));
    buildCard->setAttribute(Qt::WA_StyledBackground, true);
    auto* buildLay = new QVBoxLayout(buildCard);
    buildLay->setContentsMargins(14, 12, 14, 12);
    buildLay->setSpacing(8);

    auto* infoGrid = new QGridLayout();
    infoGrid->setHorizontalSpacing(16);
    infoGrid->setVerticalSpacing(6);
    infoGrid->addWidget(new QLabel(m_i18n->trKey(QStringLiteral("updates.version")), buildCard), 0,
                        0);
    infoGrid->addWidget(new QLabel(QStringLiteral("<b>v%1</b>").arg(build.version), buildCard), 0,
                        1);
    infoGrid->addWidget(new QLabel(m_i18n->trKey(QStringLiteral("updates.channel")), buildCard), 0,
                        2);
    infoGrid->addWidget(
        new QLabel(QStringLiteral("<b>%1</b>").arg(channelDisplayName(build.channel, m_i18n)),
                   buildCard),
        0, 3);
    infoGrid->addWidget(new QLabel(m_i18n->trKey(QStringLiteral("updates.commit")), buildCard), 1,
                        0);
    infoGrid->addWidget(
        new QLabel(QStringLiteral("<code>%1</code>").arg(build.commitShort), buildCard), 1, 1);
    infoGrid->addWidget(
        new QLabel(m_i18n->trKey(QStringLiteral("updates.install_kind")), buildCard), 1, 2);
    infoGrid->addWidget(new QLabel(installKindDisplayName(build.installKind, m_i18n), buildCard), 1,
                        3);
    buildLay->addLayout(infoGrid);

    auto* topCtrlRow = new QHBoxLayout();
    m_autoUpdateCheck =
        new QCheckBox(m_i18n->trKey(QStringLiteral("updates.auto_check")), buildCard);
    m_autoUpdateCheck->setChecked(m_appSettings->autoUpdateCheckEnabled());
    m_checkUpdatesBtn =
        new QPushButton(m_i18n->trKey(QStringLiteral("updates.check_now")), buildCard);
    topCtrlRow->addWidget(m_autoUpdateCheck, 1);
    topCtrlRow->addWidget(m_checkUpdatesBtn);
    buildLay->addLayout(topCtrlRow);
    updLay->addWidget(buildCard);

    m_updateStatusLbl = new QLabel(updPage);
    m_updateStatusLbl->setWordWrap(true);
    updLay->addWidget(m_updateStatusLbl);

    m_updateCard = new QFrame(updPage);
    m_updateCard->setObjectName(QStringLiteral("glassCard"));
    m_updateCard->setAttribute(Qt::WA_StyledBackground, true);
    auto* cardLay = new QVBoxLayout(m_updateCard);
    cardLay->setContentsMargins(14, 12, 14, 12);
    cardLay->setSpacing(8);

    m_updateTitleLbl = new QLabel(m_updateCard);
    m_updateTitleLbl->setStyleSheet(QStringLiteral("font-weight: 700; color: #10b981;"));
    cardLay->addWidget(m_updateTitleLbl);

    m_updateNotesLbl = new QLabel(m_updateCard);
    m_updateNotesLbl->setWordWrap(true);
    m_updateNotesLbl->setStyleSheet(QStringLiteral("font-size: 12px; color: #cbd5e1;"));
    cardLay->addWidget(m_updateNotesLbl);

    m_updateHintLbl = new QLabel(m_updateCard);
    m_updateHintLbl->setWordWrap(true);
    m_updateHintLbl->setStyleSheet(QStringLiteral("font-size: 11px; color: #94a3b8;"));
    cardLay->addWidget(m_updateHintLbl);

    m_updateProgress = new QProgressBar(m_updateCard);
    m_updateProgress->setRange(0, 100);
    m_updateProgress->hide();
    cardLay->addWidget(m_updateProgress);

    auto* updBtnRow = new QHBoxLayout();
    m_installUpdateBtn =
        new QPushButton(m_i18n->trKey(QStringLiteral("updates.install")), m_updateCard);
    m_installUpdateBtn->setObjectName(QStringLiteral("primaryCta"));
    m_restartBtn =
        new QPushButton(m_i18n->trKey(QStringLiteral("updates.restart_now")), m_updateCard);
    m_restartBtn->setObjectName(QStringLiteral("primaryCta"));
    m_openReleaseBtn =
        new QPushButton(m_i18n->trKey(QStringLiteral("updates.open_release")), m_updateCard);
    m_skipUpdateBtn = new QPushButton(m_i18n->trKey(QStringLiteral("updates.skip")), m_updateCard);

    updBtnRow->addWidget(m_installUpdateBtn);
    updBtnRow->addWidget(m_restartBtn);
    updBtnRow->addWidget(m_openReleaseBtn);
    updBtnRow->addWidget(m_skipUpdateBtn);
    updBtnRow->addStretch(1);
    cardLay->addLayout(updBtnRow);
    updLay->addWidget(m_updateCard);

    auto* changelogHdr =
        new QLabel(m_i18n->trKey(QStringLiteral("updates.changelog_title")), updPage);
    changelogHdr->setStyleSheet(QStringLiteral("font-weight: 700; margin-top: 4px;"));
    updLay->addWidget(changelogHdr);

    m_changelogView = new QTextBrowser(updPage);
    m_changelogView->setOpenExternalLinks(true);
    m_changelogView->setMinimumHeight(130);
    updLay->addWidget(m_changelogView, 1);

    m_tabs->addTab(updPage, m_i18n->trKey(QStringLiteral("dlg.settings.updates")));

    root->addWidget(m_tabs, 1);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText(m_i18n->trKey(QStringLiteral("common.ok")));
    buttons->button(QDialogButtonBox::Cancel)
        ->setText(m_i18n->trKey(QStringLiteral("common.cancel")));
    root->addWidget(buttons);

    connect(ssBrowse, &QPushButton::clicked, this, [this]() {
        const QString dir =
            QFileDialog::getExistingDirectory(this, QString(), m_screenshotDirEdit->text());
        if (!dir.isEmpty()) {
            m_screenshotDirEdit->setText(dir);
        }
    });
    connect(resetScBtn, &QPushButton::clicked, this, [this]() {
        m_shortcuts->resetToDefaults();
        populateShortcutsTable();
    });

    connect(m_checkUpdatesBtn, &QPushButton::clicked, this,
            [this]() { m_updater->checkForUpdates(true); });
    connect(m_installUpdateBtn, &QPushButton::clicked, this,
            [this]() { m_updater->installUpdate(); });
    connect(m_restartBtn, &QPushButton::clicked, this,
            [this]() { m_updater->restartAfterUpdate(); });
    connect(m_openReleaseBtn, &QPushButton::clicked, this, [this]() {
        if (const auto info = m_updater->latestInfo()) {
            if (!info->releaseUrl.isEmpty()) {
                QDesktopServices::openUrl(QUrl(info->releaseUrl));
            }
        }
    });
    connect(m_skipUpdateBtn, &QPushButton::clicked, this,
            [this]() { m_updater->skipCurrentUpdate(); });

    connect(m_updater, &settings::AppUpdater::stateChanged, this,
            &SettingsDialog::refreshUpdatesTab);
    connect(m_updater, &settings::AppUpdater::installProgress, this, [this](int pct) {
        m_updateProgress->show();
        m_updateProgress->setValue(pct);
        m_installUpdateBtn->setText(m_i18n->trKey(QStringLiteral("updates.installing")).arg(pct));
    });
    connect(m_updater, &settings::AppUpdater::checkFailed, this, [this](const QString& err) {
        m_updateStatusLbl->setText(QStringLiteral("⚠ %1").arg(err));
    });
    connect(m_updater, &settings::AppUpdater::installFinished, this,
            [this](bool ok, const QString& msg) {
                if (!ok) {
                    m_updateStatusLbl->setText(QStringLiteral("⚠ %1").arg(msg));
                }
                refreshUpdatesTab();
            });

    connect(buttons, &QDialogButtonBox::accepted, this, [this]() {
        applyAndSave();
        accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    populateChangelog();
    refreshUpdatesTab();
}

void SettingsDialog::setCurrentTab(int index) {
    if (index >= 0 && index < m_tabs->count()) {
        m_tabs->setCurrentIndex(index);
    }
}

void SettingsDialog::refreshUpdatesTab() {
    const bool checking = m_updater->isChecking();
    const bool installing = m_updater->isInstalling();
    const bool installed = m_updater->isInstalledReady();
    const auto info = m_updater->latestInfo();

    m_checkUpdatesBtn->setEnabled(!checking && !installing);
    m_checkUpdatesBtn->setText(m_i18n->trKey(checking ? QStringLiteral("updates.checking")
                                                      : QStringLiteral("updates.check_now")));

    if (installed) {
        m_updateStatusLbl->setText(m_i18n->trKey(QStringLiteral("updates.installed_ready")));
        m_updateCard->show();
        m_updateProgress->hide();
        m_installUpdateBtn->hide();
        m_restartBtn->show();
        m_skipUpdateBtn->hide();
        m_updateHintLbl->hide();
        return;
    }

    if (info && info->available) {
        m_updateStatusLbl->clear();
        m_updateCard->show();
        m_updateTitleLbl->setText(QStringLiteral("%1 %2").arg(
            m_i18n->trKey(QStringLiteral("updates.available")), info->latestVersion));
        m_updateNotesLbl->setText(info->releaseNotes.left(420));
        m_updateNotesLbl->setVisible(!info->releaseNotes.isEmpty());

        m_installUpdateBtn->setVisible(info->canSelfInstall);
        m_installUpdateBtn->setEnabled(!installing);
        if (!installing) {
            m_installUpdateBtn->setText(m_i18n->trKey(QStringLiteral("updates.install")));
        }
        m_updateProgress->setVisible(installing);
        m_restartBtn->hide();
        m_openReleaseBtn->setVisible(!info->releaseUrl.isEmpty());
        m_skipUpdateBtn->setVisible(m_appSettings->skippedUpdateVersion() != info->latestVersion);
        m_skipUpdateBtn->setEnabled(!installing);

        if (!info->canSelfInstall) {
            m_updateHintLbl->setText(m_i18n->trKey(QStringLiteral("updates.manual_hint")));
            m_updateHintLbl->show();
        } else {
            m_updateHintLbl->hide();
        }
    } else {
        m_updateCard->hide();
        m_updateStatusLbl->setText(info ? m_i18n->trKey(QStringLiteral("updates.up_to_date"))
                                        : QString());
    }
}

void SettingsDialog::populateChangelog() {
    const bool includeDev = (m_updater->buildInfo().channel == settings::UpdateChannel::Dev);
    const QString path = QFileInfo::exists(QStringLiteral(":/changelog.json"))
                             ? QStringLiteral(":/changelog.json")
                             : QStringLiteral("data/changelog.json");
    const auto entries = settings::AppUpdater::loadChangelog(path, includeDev, m_i18n->language());

    QString html;
    for (const auto& entry : entries) {
        html += QStringLiteral("<p><b>%1</b> — %2 <span style='color:#94a3b8'>(%3)</span></p><ul>")
                    .arg(entry.version.toHtmlEscaped(), entry.codename.toHtmlEscaped(),
                         entry.date.toHtmlEscaped());
        for (const QString& item : entry.added) {
            html += QStringLiteral("<li>+ %1</li>").arg(item.toHtmlEscaped());
        }
        for (const QString& item : entry.changed) {
            html += QStringLiteral("<li>• %1</li>").arg(item.toHtmlEscaped());
        }
        for (const QString& item : entry.fixed) {
            html += QStringLiteral("<li>✓ %1</li>").arg(item.toHtmlEscaped());
        }
        html += QStringLiteral("</ul>");
    }
    m_changelogView->setHtml(html);
}

void SettingsDialog::populateShortcutsTable() {
    const auto map = m_shortcuts->allShortcuts();
    m_shortcutTable->setRowCount(map.size());
    int row = 0;
    for (auto it = map.cbegin(); it != map.cend(); ++it, ++row) {
        auto* idItem = new QTableWidgetItem(it.key());
        idItem->setFlags(idItem->flags() & ~Qt::ItemIsEditable);
        m_shortcutTable->setItem(row, 0, idItem);

        auto* edit = new QKeySequenceEdit(it.value(), m_shortcutTable);
        m_shortcutTable->setCellWidget(row, 1, edit);
    }
}

void SettingsDialog::applyAndSave() {
    m_appSettings->setLanguage(
        static_cast<settings::AppLanguage>(m_langCombo->currentData().toInt()));
    m_appSettings->setTheme(static_cast<settings::ThemeMode>(m_themeCombo->currentData().toInt()));
    m_appSettings->setIconStyle(
        static_cast<settings::AppIconStyle>(m_iconStyleCombo->currentData().toInt()));
    m_appSettings->setHwAccelMode(
        static_cast<engine::HwAccelMode>(m_hwdecCombo->currentData().toInt()));
    m_appSettings->setResumePlaybackEnabled(m_resumeCheck->isChecked());
    m_appSettings->setGaplessPlaybackEnabled(m_gaplessCheck->isChecked());
    m_appSettings->setAudioVisualizerEnabled(m_visualizerCheck->isChecked());
    m_appSettings->setScreenshotDirectory(m_screenshotDirEdit->text().trimmed());
    m_appSettings->setAutoUpdateCheckEnabled(m_autoUpdateCheck->isChecked());
    m_appSettings->sync();

    for (int row = 0; row < m_shortcutTable->rowCount(); ++row) {
        const QString id = m_shortcutTable->item(row, 0)->text();
        if (auto* edit = qobject_cast<QKeySequenceEdit*>(m_shortcutTable->cellWidget(row, 1))) {
            m_shortcuts->setShortcut(id, edit->keySequence());
        }
    }

    emit settingsApplied();
}

} // namespace memi::ui
