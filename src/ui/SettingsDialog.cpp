#include "ui/SettingsDialog.h"

#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeySequenceEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>

namespace memi::ui {

SettingsDialog::SettingsDialog(settings::AppSettings* appSettings,
                               settings::ShortcutManager* shortcuts, settings::I18nManager* i18n,
                               QWidget* parent)
    : QDialog(parent), m_appSettings(appSettings), m_shortcuts(shortcuts), m_i18n(i18n) {
    setWindowTitle(m_i18n->trKey(QStringLiteral("dlg.settings.title")));
    resize(560, 440);

    auto* root = new QVBoxLayout(this);
    auto* tabs = new QTabWidget(this);

    // Tab 1: General & Engine
    auto* genPage = new QWidget(this);
    auto* form = new QFormLayout(genPage);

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

    tabs->addTab(genPage, m_i18n->trKey(QStringLiteral("dlg.settings.general")));

    // Tab 2: Shortcuts
    auto* scPage = new QWidget(this);
    auto* scLay = new QVBoxLayout(scPage);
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
    tabs->addTab(scPage, m_i18n->trKey(QStringLiteral("dlg.settings.shortcuts")));

    populateShortcutsTable();

    root->addWidget(tabs, 1);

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
    connect(buttons, &QDialogButtonBox::accepted, this, [this]() {
        applyAndSave();
        accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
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
    m_appSettings->setHwAccelMode(
        static_cast<engine::HwAccelMode>(m_hwdecCombo->currentData().toInt()));
    m_appSettings->setResumePlaybackEnabled(m_resumeCheck->isChecked());
    m_appSettings->setAudioVisualizerEnabled(m_visualizerCheck->isChecked());
    m_appSettings->setScreenshotDirectory(m_screenshotDirEdit->text().trimmed());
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
