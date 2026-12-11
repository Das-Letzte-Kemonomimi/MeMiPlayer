#include "ui/SettingsDialog.h"

#include "settings/ThemeManager.h"
#include "ui/UiIcons.h"

#include <QApplication>
#include <QDate>
#include <QDateTime>
#include <QDesktopServices>
#include <QEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QKeySequenceEdit>
#include <QLinearGradient>
#include <QLocale>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QScrollArea>
#include <QStyle>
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

QFrame* makeSectionCard(QWidget* parent) {
    auto* card = new QFrame(parent);
    card->setObjectName(QStringLiteral("settingsCard"));
    card->setAttribute(Qt::WA_StyledBackground, true);
    return card;
}

class PillSwitch final : public QCheckBox {
  public:
    explicit PillSwitch(QWidget* parent) : QCheckBox(parent) {
        setFixedSize(50, 30);
        setCursor(Qt::PointingHandCursor);
        setFocusPolicy(Qt::StrongFocus);
    }

  protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setOpacity(isEnabled() ? 1.0 : 0.45);

        const QRectF track = QRectF(rect()).adjusted(2, 4, -2, -4);
        QLinearGradient gradient(track.topLeft(), track.topRight());
        if (isChecked()) {
            gradient.setColorAt(0, QColor(QStringLiteral("#c026d3")));
            gradient.setColorAt(1, QColor(QStringLiteral("#ec4899")));
        } else {
            gradient.setColorAt(0, palette().color(QPalette::Mid).darker(120));
            gradient.setColorAt(1, palette().color(QPalette::Mid));
        }

        painter.setPen(QPen(isChecked() ? QColor(QStringLiteral("#f0abfc"))
                                        : palette().color(QPalette::Midlight),
                            1));
        painter.setBrush(gradient);
        painter.drawRoundedRect(track, track.height() / 2, track.height() / 2);

        constexpr qreal knobSize = 16;
        const qreal knobX = isChecked() ? track.right() - knobSize - 3 : track.left() + 3;
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(QStringLiteral("#fffaff")));
        painter.drawEllipse(QRectF(knobX, track.center().y() - knobSize / 2, knobSize, knobSize));

        if (hasFocus()) {
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(QColor(QStringLiteral("#e9d5ff")), 1, Qt::DashLine));
            painter.drawRoundedRect(track.adjusted(-2, -2, 2, 2), 14, 14);
        }
    }

    bool hitButton(const QPoint& pos) const override { return rect().contains(pos); }
};

QWidget* makePageTitleBanner(icons::Name icon, const QString& title, QWidget* parent) {
    auto* row = new QWidget(parent);
    auto* lay = new QHBoxLayout(row);
    lay->setContentsMargins(0, 0, 0, 6);
    lay->setSpacing(12);

    auto* iconBox = new QLabel(row);
    iconBox->setFixedSize(40, 40);
    iconBox->setAlignment(Qt::AlignCenter);
    iconBox->setPixmap(icons::make(icon).pixmap(22, 22));
    iconBox->setStyleSheet(QStringLiteral("background-color: rgba(168, 85, 247, 50); "
                                          "border: 1px solid rgba(192, 132, 252, 120); "
                                          "border-radius: 12px;"));

    auto* titleLbl = new QLabel(title, row);
    titleLbl->setStyleSheet(QStringLiteral("font-family: Georgia, 'Noto Serif', serif; "
                                           "font-size: 20px; font-weight: 700;"));

    lay->addWidget(iconBox);
    lay->addWidget(titleLbl);
    lay->addStretch(1);
    return row;
}

QScrollArea* wrapInScrollArea(QWidget* content, QWidget* parent) {
    auto* scroll = new QScrollArea(parent);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    content->setObjectName(QStringLiteral("scrollContents"));
    scroll->setWidget(content);
    return scroll;
}

void setCardSelected(QFrame* frame, QLabel* badge, bool selected) {
    if (badge) {
        badge->setVisible(selected);
    }
    if (frame && frame->property("selected").toBool() != selected) {
        frame->setProperty("selected", selected);
        frame->style()->unpolish(frame);
        frame->style()->polish(frame);
        frame->update();
    }
}

void setStatusCardSuccess(QFrame* card, bool success) {
    const QString status = success ? QStringLiteral("success") : QStringLiteral("error");
    if (!card || card->property("status").toString() == status) {
        return;
    }
    card->setProperty("status", status);
    card->style()->unpolish(card);
    card->style()->polish(card);
    card->update();
}

} // namespace

SettingsDialog::SettingsDialog(settings::AppSettings* appSettings,
                               settings::ShortcutManager* shortcuts, settings::I18nManager* i18n,
                               QWidget* parent, settings::AppUpdater* updater)
    : QDialog(parent), m_appSettings(appSettings), m_shortcuts(shortcuts), m_i18n(i18n),
      m_updater(updater ? updater : new settings::AppUpdater(appSettings, this)),
      m_initialPreset(appSettings->themePreset()), m_selectedPreset(m_initialPreset),
      m_selectedIconStyle(appSettings->iconStyle()),
      m_selectedLayoutMode(appSettings->layoutMode()) {
    setWindowTitle(m_i18n->trKey(QStringLiteral("dlg.settings.title")));
    setMinimumSize(820, 560);
    resize(980, 680);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    root->addWidget(buildHeaderBar());

    auto* body = new QHBoxLayout();
    body->setContentsMargins(14, 12, 14, 12);
    body->setSpacing(14);

    body->addWidget(buildSidebar());

    m_stack = new QStackedWidget(this);
    m_stack->addWidget(wrapInScrollArea(buildGeneralPage(), m_stack));
    m_stack->addWidget(wrapInScrollArea(buildAppearancePage(), m_stack));
    m_stack->addWidget(wrapInScrollArea(buildPlaybackPage(), m_stack));
    m_stack->addWidget(wrapInScrollArea(buildServicesPage(), m_stack));
    m_stack->addWidget(buildShortcutsPage());
    m_stack->addWidget(wrapInScrollArea(buildUpdatesPage(), m_stack));
    m_stack->addWidget(wrapInScrollArea(buildAboutPage(), m_stack));
    body->addWidget(m_stack, 1);

    root->addLayout(body, 1);

    // Bottom footer action bar
    auto* footer = new QFrame(this);
    footer->setObjectName(QStringLiteral("settingsHeaderBar"));
    footer->setAttribute(Qt::WA_StyledBackground, true);
    auto* footLay = new QHBoxLayout(footer);
    footLay->setContentsMargins(20, 10, 20, 12);
    footLay->setSpacing(10);

    auto* cancelBtn = new QPushButton(m_i18n->trKey(QStringLiteral("common.cancel")), footer);
    auto* okBtn = new QPushButton(m_i18n->trKey(QStringLiteral("common.ok")), footer);
    okBtn->setObjectName(QStringLiteral("primaryCta"));
    okBtn->setDefault(true);

    footLay->addStretch(1);
    footLay->addWidget(cancelBtn);
    footLay->addWidget(okBtn);
    root->addWidget(footer);

    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    connect(okBtn, &QPushButton::clicked, this, [this]() {
        applyAndSave();
        accept();
    });
    connect(this, &QDialog::rejected, this, [this]() {
        if (m_selectedPreset != m_initialPreset && qApp) {
            settings::ThemeManager::applyTheme(*qApp, m_initialPreset);
        }
    });

    populateShortcutsTable();
    populateChangelog();
    refreshUpdatesTab();
    refreshSelectionCards();
    setCurrentTab(GeneralSection);
}

QWidget* SettingsDialog::buildHeaderBar() {
    auto* header = new QFrame(this);
    header->setObjectName(QStringLiteral("settingsHeaderBar"));
    header->setAttribute(Qt::WA_StyledBackground, true);

    auto* lay = new QHBoxLayout(header);
    lay->setContentsMargins(18, 14, 18, 14);
    lay->setSpacing(12);

    auto* badgeIcon = new QLabel(header);
    badgeIcon->setObjectName(QStringLiteral("settingsBrandIcon"));
    badgeIcon->setFixedSize(40, 40);
    badgeIcon->setAlignment(Qt::AlignCenter);
    badgeIcon->setPixmap(icons::make(icons::Name::Settings).pixmap(22, 22));
    badgeIcon->setStyleSheet(
        QStringLiteral("background: qlineargradient(x1:0, y1:0, x2:1, y2:1, "
                       "stop:0 rgba(147, 51, 234, 115), stop:1 rgba(236, 72, 153, 105)); "
                       "border: 1px solid rgba(192, 132, 252, 140); "
                       "border-radius: 12px;"));

    auto* textCol = new QVBoxLayout();
    textCol->setSpacing(2);
    auto* titleLbl = new QLabel(m_i18n->trKey(QStringLiteral("dlg.settings.title")), header);
    titleLbl->setStyleSheet(QStringLiteral("font-family: Georgia, 'Noto Serif', serif; "
                                           "font-size: 19px; font-weight: 700;"));
    auto* subLbl = new QLabel(m_i18n->trKey(QStringLiteral("dlg.settings.subtitle")), header);
    subLbl->setObjectName(QStringLiteral("mutedSubtitle"));
    textCol->addWidget(titleLbl);
    textCol->addWidget(subLbl);

    lay->addWidget(badgeIcon);
    lay->addLayout(textCol, 1);
    return header;
}

QWidget* SettingsDialog::buildSidebar() {
    auto* sidebar = new QFrame(this);
    sidebar->setObjectName(QStringLiteral("settingsSidebar"));
    sidebar->setAttribute(Qt::WA_StyledBackground, true);
    sidebar->setFixedWidth(232);

    auto* lay = new QVBoxLayout(sidebar);
    lay->setContentsMargins(12, 16, 12, 16);
    lay->setSpacing(6);

    m_navGroup = new QButtonGroup(this);
    m_navGroup->setExclusive(true);

    auto addHeader = [sidebar, lay](const QString& text) {
        auto* lbl = new QLabel(text, sidebar);
        lbl->setObjectName(QStringLiteral("sidebarSectionHeader"));
        lay->addWidget(lbl);
    };

    auto addNavBtn = [this, sidebar, lay](int id, icons::Name icon, const QString& label) {
        auto* btn = new QPushButton(label, sidebar);
        btn->setObjectName(QStringLiteral("sidebarNavBtn"));
        btn->setIcon(icons::make(icon));
        btn->setIconSize(QSize(17, 17));
        btn->setCheckable(true);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setFocusPolicy(Qt::StrongFocus);
        m_navGroup->addButton(btn, id);
        lay->addWidget(btn);
        return btn;
    };

    addHeader(m_i18n->trKey(QStringLiteral("dlg.settings.sec.personal")));
    addNavBtn(GeneralSection, icons::Name::Settings,
              m_i18n->trKey(QStringLiteral("dlg.settings.general")));
    addNavBtn(AppearanceSection, icons::Name::Appearance,
              m_i18n->trKey(QStringLiteral("dlg.settings.appearance")));

    lay->addSpacing(8);
    addHeader(m_i18n->trKey(QStringLiteral("dlg.settings.sec.playback")));
    addNavBtn(PlaybackSection, icons::Name::Playback,
              m_i18n->trKey(QStringLiteral("dlg.settings.playback")));
    addNavBtn(ServicesSection, icons::Name::Services,
              m_i18n->trKey(QStringLiteral("dlg.settings.services")));
    addNavBtn(ShortcutsSection, icons::Name::Keyboard,
              m_i18n->trKey(QStringLiteral("dlg.settings.shortcuts")));

    lay->addSpacing(8);
    addHeader(m_i18n->trKey(QStringLiteral("dlg.settings.sec.system")));
    m_updatesNavBtn = addNavBtn(UpdatesSection, icons::Name::Updates,
                                m_i18n->trKey(QStringLiteral("dlg.settings.updates")));
    addNavBtn(AboutSection, icons::Name::About,
              m_i18n->trKey(QStringLiteral("dlg.settings.about")));

    lay->addStretch(1);

    connect(m_navGroup, &QButtonGroup::idClicked, this, &SettingsDialog::setCurrentTab);
    return sidebar;
}

QWidget* SettingsDialog::buildGeneralPage() {
    auto* page = new QWidget(this);
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(24, 20, 24, 20);
    lay->setSpacing(14);

    lay->addWidget(makePageTitleBanner(
        icons::Name::Settings, m_i18n->trKey(QStringLiteral("dlg.settings.general")), page));

    // Language & Screenshots card
    auto* langCard = makeSectionCard(page);
    auto* form = new QFormLayout(langCard);
    form->setContentsMargins(18, 16, 18, 16);
    form->setSpacing(12);

    m_langCombo = new QComboBox(langCard);
    m_langCombo->addItem(QStringLiteral("Polski"), static_cast<int>(settings::AppLanguage::Polish));
    m_langCombo->addItem(QStringLiteral("English"),
                         static_cast<int>(settings::AppLanguage::English));
    m_langCombo->setCurrentIndex(m_appSettings->language() == settings::AppLanguage::English ? 1
                                                                                             : 0);
    form->addRow(m_i18n->trKey(QStringLiteral("dlg.settings.lang")), m_langCombo);

    auto* ssRow = new QHBoxLayout();
    m_screenshotDirEdit = new QLineEdit(m_appSettings->screenshotDirectory(), langCard);
    auto* ssBrowse = new QPushButton(m_i18n->trKey(QStringLiteral("common.browse")), langCard);
    ssRow->addWidget(m_screenshotDirEdit, 1);
    ssRow->addWidget(ssBrowse);
    form->addRow(m_i18n->trKey(QStringLiteral("dlg.settings.screenshots")), ssRow);
    lay->addWidget(langCard);

    connect(ssBrowse, &QPushButton::clicked, this, [this]() {
        const QString dir =
            QFileDialog::getExistingDirectory(this, QString(), m_screenshotDirEdit->text());
        if (!dir.isEmpty()) {
            m_screenshotDirEdit->setText(dir);
        }
    });

    auto* volumeOsdCard = makeSectionCard(page);
    auto* volumeOsdLayout = new QVBoxLayout(volumeOsdCard);
    volumeOsdLayout->setContentsMargins(18, 16, 18, 16);
    volumeOsdLayout->setSpacing(10);

    auto* volumeOsdTitle =
        new QLabel(m_i18n->trKey(QStringLiteral("dlg.settings.volume_osd_title")), volumeOsdCard);
    volumeOsdTitle->setStyleSheet(
        QStringLiteral("font-weight: 700; font-size: 12px; letter-spacing: 0.6px;"));
    auto* volumeOsdDescription =
        new QLabel(m_i18n->trKey(QStringLiteral("dlg.settings.volume_osd_desc")), volumeOsdCard);
    volumeOsdDescription->setObjectName(QStringLiteral("mutedSubtitle"));
    volumeOsdDescription->setWordWrap(true);
    volumeOsdLayout->addWidget(volumeOsdTitle);
    volumeOsdLayout->addWidget(volumeOsdDescription);

    auto* volumeOsdForm = new QFormLayout();
    volumeOsdForm->setSpacing(12);
    m_volumeOsdPositionCombo = new QComboBox(volumeOsdCard);
    const std::array<std::pair<settings::VolumeOsdPosition, QString>, 5> volumeOsdPositions{{
        {settings::VolumeOsdPosition::TopLeft,
         m_i18n->trKey(QStringLiteral("dlg.settings.volume_osd_top_left"))},
        {settings::VolumeOsdPosition::TopRight,
         m_i18n->trKey(QStringLiteral("dlg.settings.volume_osd_top_right"))},
        {settings::VolumeOsdPosition::Center,
         m_i18n->trKey(QStringLiteral("dlg.settings.volume_osd_center"))},
        {settings::VolumeOsdPosition::BottomLeft,
         m_i18n->trKey(QStringLiteral("dlg.settings.volume_osd_bottom_left"))},
        {settings::VolumeOsdPosition::BottomRight,
         m_i18n->trKey(QStringLiteral("dlg.settings.volume_osd_bottom_right"))},
    }};
    for (const auto& [position, label] : volumeOsdPositions) {
        m_volumeOsdPositionCombo->addItem(label, static_cast<int>(position));
    }
    const int volumeOsdIndex =
        m_volumeOsdPositionCombo->findData(static_cast<int>(m_appSettings->volumeOsdPosition()));
    m_volumeOsdPositionCombo->setCurrentIndex(volumeOsdIndex >= 0 ? volumeOsdIndex : 1);
    volumeOsdForm->addRow(m_i18n->trKey(QStringLiteral("dlg.settings.volume_osd_position")),
                          m_volumeOsdPositionCombo);
    volumeOsdLayout->addLayout(volumeOsdForm);
    lay->addWidget(volumeOsdCard);

    // App Icon Style card selector
    auto* iconCard = makeSectionCard(page);
    auto* iconCardLay = new QVBoxLayout(iconCard);
    iconCardLay->setContentsMargins(18, 16, 18, 16);
    iconCardLay->setSpacing(10);

    auto* iconHdr =
        new QLabel(m_i18n->trKey(QStringLiteral("dlg.settings.icon_section")), iconCard);
    iconHdr->setStyleSheet(
        QStringLiteral("font-weight: 700; font-size: 12px; letter-spacing: 0.6px;"));
    auto* iconDesc = new QLabel(m_i18n->trKey(QStringLiteral("dlg.settings.icon_desc")), iconCard);
    iconDesc->setObjectName(QStringLiteral("mutedSubtitle"));
    iconCardLay->addWidget(iconHdr);
    iconCardLay->addWidget(iconDesc);

    auto* cardsRow = new QHBoxLayout();
    cardsRow->setSpacing(12);

    const std::array<std::pair<settings::AppIconStyle, QString>, 2> iconChoices{{
        {settings::AppIconStyle::LineArt, m_i18n->trKey(QStringLiteral("icon.style.lineout"))},
        {settings::AppIconStyle::NeonGlow, m_i18n->trKey(QStringLiteral("icon.style.glow"))},
    }};

    for (const auto& [style, labelText] : iconChoices) {
        auto* card = new QFrame(iconCard);
        card->setObjectName(QStringLiteral("iconChoiceCard"));
        card->setAttribute(Qt::WA_StyledBackground, true);
        card->setCursor(Qt::PointingHandCursor);
        card->setProperty("cardKind", QStringLiteral("icon"));
        card->setProperty("cardValue", static_cast<int>(style));
        card->installEventFilter(this);

        auto* hLay = new QHBoxLayout(card);
        hLay->setContentsMargins(14, 12, 14, 12);
        hLay->setSpacing(12);

        auto* previewLbl = new QLabel(card);
        previewLbl->setFixedSize(40, 40);
        previewLbl->setPixmap(QIcon(settings::AppSettings::iconResourcePath(style)).pixmap(40, 40));

        auto* nameLbl = new QLabel(labelText, card);
        nameLbl->setStyleSheet(QStringLiteral("font-weight: 600;"));
        nameLbl->setWordWrap(true);

        auto* badge = new QLabel(m_i18n->trKey(QStringLiteral("dlg.settings.current_badge")), card);
        badge->setObjectName(QStringLiteral("currentBadge"));

        hLay->addWidget(previewLbl);
        hLay->addWidget(nameLbl, 1);
        hLay->addWidget(badge, 0, Qt::AlignTop);

        cardsRow->addWidget(card, 1);
        m_iconCards.push_back({style, card, badge});
    }

    iconCardLay->addLayout(cardsRow);
    lay->addWidget(iconCard);
    lay->addStretch(1);
    return page;
}

QWidget* SettingsDialog::buildAppearancePage() {
    auto* page = new QWidget(this);
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(24, 20, 24, 20);
    lay->setSpacing(16);

    lay->addWidget(makePageTitleBanner(
        icons::Name::Appearance, m_i18n->trKey(QStringLiteral("dlg.settings.appearance")), page));

    // THEMES & APPEARANCE grid card (Auralune Screenshot 2 parity)
    auto* themesCard = makeSectionCard(page);
    auto* themesLay = new QVBoxLayout(themesCard);
    themesLay->setContentsMargins(18, 16, 18, 18);
    themesLay->setSpacing(10);

    auto* hdr = new QLabel(m_i18n->trKey(QStringLiteral("dlg.settings.themes_header")), themesCard);
    hdr->setStyleSheet(QStringLiteral("font-weight: 700; font-size: 12px; letter-spacing: 0.6px;"));
    auto* desc = new QLabel(m_i18n->trKey(QStringLiteral("dlg.settings.themes_desc")), themesCard);
    desc->setObjectName(QStringLiteral("mutedSubtitle"));
    desc->setWordWrap(true);
    themesLay->addWidget(hdr);
    themesLay->addWidget(desc);

    auto* grid = new QGridLayout();
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(12);

    const auto& available = settings::ThemeManager::availableThemes();
    const bool isPl = (m_i18n->language() == settings::AppLanguage::Polish);
    for (int i = 0; i < available.size(); ++i) {
        const auto& t = available.at(i);

        auto* card = new QFrame(themesCard);
        card->setObjectName(QStringLiteral("themeCard"));
        card->setAttribute(Qt::WA_StyledBackground, true);
        card->setCursor(Qt::PointingHandCursor);
        card->setProperty("cardKind", QStringLiteral("theme"));
        card->setProperty("cardValue", static_cast<int>(t.id));
        card->installEventFilter(this);

        auto* cLay = new QVBoxLayout(card);
        cLay->setContentsMargins(14, 12, 14, 12);
        cLay->setSpacing(8);

        auto* topRow = new QHBoxLayout();
        topRow->setSpacing(6);
        auto* title = new QLabel(t.name, card);
        title->setStyleSheet(QStringLiteral("font-weight: 700; font-size: 13px;"));
        auto* badge = new QLabel(m_i18n->trKey(QStringLiteral("dlg.settings.current_badge")), card);
        badge->setObjectName(QStringLiteral("currentBadge"));
        topRow->addWidget(title, 1);
        topRow->addWidget(badge);
        cLay->addLayout(topRow);

        auto* sub = new QLabel(isPl ? t.descriptionPl : t.descriptionEn, card);
        sub->setObjectName(QStringLiteral("mutedSubtitle"));
        sub->setWordWrap(true);
        sub->setMinimumHeight(34);
        cLay->addWidget(sub);

        auto* swatchRow = new QHBoxLayout();
        swatchRow->setSpacing(6);
        for (const QString& hex : t.swatches) {
            auto* dot = new QLabel(card);
            dot->setFixedSize(16, 16);
            dot->setStyleSheet(QStringLiteral("background-color: %1; border-radius: 5px; "
                                              "border: 1px solid rgba(255, 255, 255, 95);")
                                   .arg(hex));
            swatchRow->addWidget(dot);
        }
        swatchRow->addStretch(1);
        cLay->addLayout(swatchRow);

        grid->addWidget(card, i / 3, i % 3);
        m_themeCards.push_back({t.id, card, badge});
    }

    themesLay->addLayout(grid);
    lay->addWidget(themesCard);

    // PAGE WIDTH selector card (Centered vs Wide wireframe previews)
    auto* widthCard = makeSectionCard(page);
    auto* widthLay = new QVBoxLayout(widthCard);
    widthLay->setContentsMargins(18, 16, 18, 18);
    widthLay->setSpacing(10);

    auto* wHdr = new QLabel(m_i18n->trKey(QStringLiteral("dlg.settings.page_width")), widthCard);
    wHdr->setStyleSheet(
        QStringLiteral("font-weight: 700; font-size: 12px; letter-spacing: 0.6px;"));
    auto* wDesc =
        new QLabel(m_i18n->trKey(QStringLiteral("dlg.settings.page_width_desc")), widthCard);
    wDesc->setObjectName(QStringLiteral("mutedSubtitle"));
    widthLay->addWidget(wHdr);
    widthLay->addWidget(wDesc);

    auto* widthRow = new QHBoxLayout();
    widthRow->setSpacing(12);

    const std::array<std::pair<settings::UiLayoutMode, QString>, 2> layoutChoices{{
        {settings::UiLayoutMode::Centered,
         m_i18n->trKey(QStringLiteral("dlg.settings.width_centered"))},
        {settings::UiLayoutMode::Wide, m_i18n->trKey(QStringLiteral("dlg.settings.width_wide"))},
    }};

    for (const auto& [mode, labelText] : layoutChoices) {
        auto* card = new QFrame(widthCard);
        card->setObjectName(QStringLiteral("layoutChoiceCard"));
        card->setAttribute(Qt::WA_StyledBackground, true);
        card->setCursor(Qt::PointingHandCursor);
        card->setProperty("cardKind", QStringLiteral("layout"));
        card->setProperty("cardValue", static_cast<int>(mode));
        card->installEventFilter(this);

        auto* vLay = new QVBoxLayout(card);
        vLay->setContentsMargins(14, 12, 14, 12);
        vLay->setSpacing(8);

        // Mini wireframe bar preview
        auto* wireFrame = new QFrame(card);
        wireFrame->setFixedHeight(44);
        wireFrame->setStyleSheet(
            QStringLiteral("background-color: rgba(15, 23, 42, 70); "
                           "border: 1px solid rgba(148, 163, 184, 70); border-radius: 7px;"));
        auto* wireLay = new QHBoxLayout(wireFrame);
        wireLay->setContentsMargins(mode == settings::UiLayoutMode::Centered ? 46 : 8, 8,
                                    mode == settings::UiLayoutMode::Centered ? 46 : 8, 8);
        auto* innerBar = new QFrame(wireFrame);
        innerBar->setStyleSheet(
            QStringLiteral("background-color: rgba(168, 85, 247, 55); "
                           "border: 1px solid rgba(6, 182, 212, 165); border-radius: 5px;"));
        wireLay->addWidget(innerBar);
        vLay->addWidget(wireFrame);

        auto* lblRow = new QHBoxLayout();
        auto* nameLbl = new QLabel(labelText, card);
        nameLbl->setStyleSheet(QStringLiteral("font-weight: 600;"));
        auto* badge = new QLabel(m_i18n->trKey(QStringLiteral("dlg.settings.current_badge")), card);
        badge->setObjectName(QStringLiteral("currentBadge"));
        lblRow->addWidget(nameLbl, 1);
        lblRow->addWidget(badge);
        vLay->addLayout(lblRow);

        widthRow->addWidget(card, 1);
        m_layoutCards.push_back({mode, card, badge});
    }

    widthLay->addLayout(widthRow);
    lay->addWidget(widthCard);
    lay->addStretch(1);
    return page;
}

QWidget* SettingsDialog::buildPlaybackPage() {
    auto* page = new QWidget(this);
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(24, 20, 24, 20);
    lay->setSpacing(14);

    lay->addWidget(makePageTitleBanner(
        icons::Name::Playback, m_i18n->trKey(QStringLiteral("dlg.settings.playback_title")), page));

    auto* card = makeSectionCard(page);
    auto* form = new QFormLayout(card);
    form->setContentsMargins(18, 16, 18, 16);
    form->setSpacing(12);

    m_hwdecCombo = new QComboBox(card);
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

    m_resumeCheck = new QCheckBox(m_i18n->trKey(QStringLiteral("dlg.settings.resume")), card);
    m_resumeCheck->setChecked(m_appSettings->resumePlaybackEnabled());
    form->addRow(QString(), m_resumeCheck);

    m_gaplessCheck = new QCheckBox(m_i18n->trKey(QStringLiteral("dlg.settings.gapless")), card);
    m_gaplessCheck->setChecked(m_appSettings->gaplessPlaybackEnabled());
    form->addRow(QString(), m_gaplessCheck);

    m_rememberTracksCheck =
        new QCheckBox(m_i18n->trKey(QStringLiteral("dlg.settings.remember_tracks")), card);
    m_rememberTracksCheck->setChecked(m_appSettings->rememberTrackPreferencesEnabled());
    form->addRow(QString(), m_rememberTracksCheck);

    m_visualizerCheck =
        new QCheckBox(m_i18n->trKey(QStringLiteral("dlg.settings.visualizer")), card);
    m_visualizerCheck->setChecked(m_appSettings->audioVisualizerEnabled());
    form->addRow(QString(), m_visualizerCheck);

    lay->addWidget(card);
    lay->addStretch(1);
    return page;
}

QWidget* SettingsDialog::buildServicesPage() {
    auto* page = new QWidget(this);
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(24, 20, 24, 20);
    lay->setSpacing(14);

    lay->addWidget(makePageTitleBanner(
        icons::Name::Services, m_i18n->trKey(QStringLiteral("dlg.settings.services")), page));

    auto* card = makeSectionCard(page);
    auto* form = new QFormLayout(card);
    form->setContentsMargins(18, 16, 18, 16);
    form->setSpacing(12);

    m_jellyfinUrlEdit = new QLineEdit(m_appSettings->jellyfinServerUrl(), card);
    m_jellyfinUrlEdit->setPlaceholderText(QStringLiteral("https://jellyfin.example.com"));
    form->addRow(m_i18n->trKey(QStringLiteral("services.jellyfin_url")), m_jellyfinUrlEdit);

    m_navidromeUrlEdit = new QLineEdit(m_appSettings->navidromeServerUrl(), card);
    m_navidromeUrlEdit->setPlaceholderText(QStringLiteral("https://navidrome.example.com"));
    form->addRow(m_i18n->trKey(QStringLiteral("services.navidrome_url")), m_navidromeUrlEdit);

    auto* note = new QLabel(m_i18n->trKey(QStringLiteral("services.credentials_note")), page);
    note->setObjectName(QStringLiteral("mutedSubtitle"));
    note->setWordWrap(true);
    lay->addWidget(card);
    lay->addWidget(note);
    lay->addStretch(1);
    return page;
}

QWidget* SettingsDialog::buildShortcutsPage() {
    auto* page = new QWidget(this);
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(24, 20, 24, 20);
    lay->setSpacing(12);

    lay->addWidget(makePageTitleBanner(
        icons::Name::Keyboard, m_i18n->trKey(QStringLiteral("dlg.settings.shortcuts")), page));

    auto* card = makeSectionCard(page);
    auto* cardLay = new QVBoxLayout(card);
    cardLay->setContentsMargins(14, 14, 14, 14);
    cardLay->setSpacing(10);

    m_shortcutTable = new QTableWidget(card);
    m_shortcutTable->setColumnCount(2);
    m_shortcutTable->setHorizontalHeaderLabels(
        {m_i18n->trKey(QStringLiteral("dlg.settings.shortcuts_action")),
         m_i18n->trKey(QStringLiteral("dlg.settings.shortcuts_key"))});
    m_shortcutTable->horizontalHeader()->setStretchLastSection(true);
    m_shortcutTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_shortcutTable->verticalHeader()->setVisible(false);
    cardLay->addWidget(m_shortcutTable, 1);

    auto* resetScBtn =
        new QPushButton(m_i18n->trKey(QStringLiteral("dlg.settings.reset_shortcuts")), card);
    cardLay->addWidget(resetScBtn, 0, Qt::AlignRight);
    connect(resetScBtn, &QPushButton::clicked, this, [this]() {
        m_shortcuts->resetToDefaults();
        populateShortcutsTable();
    });

    lay->addWidget(card, 1);
    return page;
}

QWidget* SettingsDialog::buildUpdatesPage() {
    auto* page = new QWidget(this);
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(24, 16, 24, 18);
    lay->setSpacing(10);

    // Page heading and direct update check action.
    auto* headerRow = new QHBoxLayout();
    headerRow->setSpacing(10);
    headerRow->addWidget(makePageTitleBanner(icons::Name::Updates,
                                             m_i18n->trKey(QStringLiteral("dlg.settings.updates")),
                                             page),
                         1);
    m_checkUpdatesBtn = new QPushButton(m_i18n->trKey(QStringLiteral("updates.check_now")), page);
    m_checkUpdatesBtn->setIcon(icons::make(icons::Name::Refresh));
    m_checkUpdatesBtn->setIconSize(QSize(16, 16));
    m_checkUpdatesBtn->setCursor(Qt::PointingHandCursor);
    headerRow->addWidget(m_checkUpdatesBtn, 0, Qt::AlignTop);
    lay->addLayout(headerRow);

    // BUILD section header
    auto* buildHdr = new QLabel(m_i18n->trKey(QStringLiteral("updates.build_section")), page);
    buildHdr->setObjectName(QStringLiteral("sidebarSectionHeader"));
    buildHdr->setStyleSheet(QStringLiteral("padding: 2px 0px;"));
    lay->addWidget(buildHdr);

    const settings::BuildInfo build = m_updater->buildInfo();

    auto* buildCard = makeSectionCard(page);
    auto* buildLay = new QVBoxLayout(buildCard);
    buildLay->setContentsMargins(0, 0, 0, 0);
    buildLay->setSpacing(0);

    auto makeDividerH = [buildCard]() {
        auto* line = new QFrame(buildCard);
        line->setObjectName(QStringLiteral("buildDivider"));
        return line;
    };
    auto makeDividerV = [buildCard]() {
        auto* line = new QFrame(buildCard);
        line->setObjectName(QStringLiteral("buildDividerV"));
        return line;
    };
    auto makeCell = [this, buildCard](const QString& key, const QString& valText, bool mono) {
        auto* cell = new QWidget(buildCard);
        auto* cLay = new QVBoxLayout(cell);
        cLay->setContentsMargins(16, 9, 16, 9);
        cLay->setSpacing(2);
        auto* meta = new QLabel(m_i18n->trKey(key), cell);
        meta->setObjectName(QStringLiteral("buildMetaLabel"));
        auto* val = new QLabel(valText, cell);
        val->setObjectName(QStringLiteral("buildValueLabel"));
        if (mono) {
            val->setStyleSheet(
                QStringLiteral("font-family: monospace; font-size: 13px; font-weight: 700;"));
        }
        cLay->addWidget(meta);
        cLay->addWidget(val);
        return cell;
    };

    auto* infoGrid = new QGridLayout();
    infoGrid->setContentsMargins(0, 0, 0, 0);
    infoGrid->setSpacing(0);
    infoGrid->setColumnStretch(0, 1);
    infoGrid->setColumnStretch(2, 1);

    infoGrid->addWidget(makeCell(QStringLiteral("updates.col_version"),
                                 QStringLiteral("v%1").arg(build.version), false),
                        0, 0);
    infoGrid->addWidget(makeDividerV(), 0, 1, 3, 1);
    infoGrid->addWidget(makeCell(QStringLiteral("updates.col_channel"),
                                 channelDisplayName(build.channel, m_i18n), false),
                        0, 2);
    infoGrid->addWidget(makeDividerH(), 1, 0);
    infoGrid->addWidget(makeDividerH(), 1, 2);
    infoGrid->addWidget(makeCell(QStringLiteral("updates.col_build"), build.commitShort, true), 2,
                        0);
    infoGrid->addWidget(makeCell(QStringLiteral("updates.col_install"),
                                 installKindDisplayName(build.installKind, m_i18n), false),
                        2, 2);
    buildLay->addLayout(infoGrid);
    buildLay->addWidget(makeDividerH());

    // Bottom auto-check toggle row inside BUILD card
    auto* autoRow = new QHBoxLayout();
    autoRow->setContentsMargins(16, 12, 16, 12);
    autoRow->setSpacing(14);
    auto* autoTextCol = new QVBoxLayout();
    autoTextCol->setSpacing(2);
    auto* autoTitle = new QLabel(m_i18n->trKey(QStringLiteral("updates.auto_title")), buildCard);
    autoTitle->setStyleSheet(QStringLiteral("font-weight: 700;"));
    m_autoUpdateDescLbl = new QLabel(buildCard);
    m_autoUpdateDescLbl->setObjectName(QStringLiteral("mutedSubtitle"));
    m_autoUpdateDescLbl->setWordWrap(true);
    autoTextCol->addWidget(autoTitle);
    autoTextCol->addWidget(m_autoUpdateDescLbl);

    m_autoUpdateCheck = new PillSwitch(buildCard);
    m_autoUpdateCheck->setObjectName(QStringLiteral("pillSwitch"));
    m_autoUpdateCheck->setAccessibleName(autoTitle->text());
    m_autoUpdateCheck->setChecked(m_appSettings->autoUpdateCheckEnabled());
    connect(m_autoUpdateCheck, &QCheckBox::toggled, this, [this](bool enabled) {
        m_appSettings->setAutoUpdateCheckEnabled(enabled);
        m_appSettings->sync();
    });

    autoRow->addLayout(autoTextCol, 1);
    autoRow->addWidget(m_autoUpdateCheck, 0, Qt::AlignVCenter);
    buildLay->addLayout(autoRow);
    lay->addWidget(buildCard);

    // Emerald "latest version" banner card
    m_updateOkCard = new QFrame(page);
    m_updateOkCard->setObjectName(QStringLiteral("updateOkCard"));
    m_updateOkCard->setAttribute(Qt::WA_StyledBackground, true);
    auto* okLay = new QHBoxLayout(m_updateOkCard);
    okLay->setContentsMargins(14, 10, 14, 10);
    okLay->setSpacing(8);
    auto* okIcon = new QLabel(m_updateOkCard);
    okIcon->setPixmap(icons::make(icons::Name::Check).pixmap(18, 18));
    m_updateOkLbl = new QLabel(m_i18n->trKey(QStringLiteral("updates.up_to_date")), m_updateOkCard);
    m_updateOkLbl->setStyleSheet(QStringLiteral("color: #34d399; font-weight: 600;"));
    okLay->addWidget(okIcon);
    okLay->addWidget(m_updateOkLbl);
    lay->addWidget(m_updateOkCard);

    // Error / checking status banner card
    m_updateErrCard = new QFrame(page);
    m_updateErrCard->setObjectName(QStringLiteral("updateErrCard"));
    m_updateErrCard->setAttribute(Qt::WA_StyledBackground, true);
    auto* errLay = new QHBoxLayout(m_updateErrCard);
    errLay->setContentsMargins(14, 10, 14, 10);
    errLay->setSpacing(8);
    m_updateStatusIcon = new QLabel(m_updateErrCard);
    m_updateStatusIcon->setPixmap(icons::make(icons::Name::Warning).pixmap(18, 18));
    m_updateStatusLbl = new QLabel(m_updateErrCard);
    m_updateStatusLbl->setWordWrap(true);
    errLay->addWidget(m_updateStatusIcon, 0, Qt::AlignTop);
    errLay->addWidget(m_updateStatusLbl);
    m_updateErrCard->hide();
    lay->addWidget(m_updateErrCard);

    // Actionable update available / downloaded card
    m_updateCard = makeSectionCard(page);
    auto* cardLay = new QVBoxLayout(m_updateCard);
    cardLay->setContentsMargins(16, 14, 16, 14);
    cardLay->setSpacing(8);

    m_updateTitleLbl = new QLabel(m_updateCard);
    m_updateTitleLbl->setStyleSheet(QStringLiteral("font-weight: 700; color: #10b981;"));
    cardLay->addWidget(m_updateTitleLbl);

    m_updateNotesLbl = new QLabel(m_updateCard);
    m_updateNotesLbl->setWordWrap(true);
    m_updateNotesLbl->setObjectName(QStringLiteral("mutedSubtitle"));
    cardLay->addWidget(m_updateNotesLbl);

    m_updateHintLbl = new QLabel(m_updateCard);
    m_updateHintLbl->setWordWrap(true);
    m_updateHintLbl->setObjectName(QStringLiteral("mutedSubtitle"));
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
    lay->addWidget(m_updateCard);

    // CHANGELOG section header + banner card
    auto* changelogSec =
        new QLabel(m_i18n->trKey(QStringLiteral("updates.changelog_section")), page);
    changelogSec->setObjectName(QStringLiteral("sidebarSectionHeader"));
    changelogSec->setStyleSheet(QStringLiteral("padding: 4px 0px 0px 0px;"));
    lay->addWidget(changelogSec);

    auto* clBanner = new QFrame(page);
    clBanner->setObjectName(QStringLiteral("changelogBannerCard"));
    clBanner->setAttribute(Qt::WA_StyledBackground, true);
    auto* clBannerLay = new QHBoxLayout(clBanner);
    clBannerLay->setContentsMargins(14, 12, 14, 12);
    clBannerLay->setSpacing(12);

    auto* clIcon = new QLabel(clBanner);
    clIcon->setFixedSize(40, 40);
    clIcon->setAlignment(Qt::AlignCenter);
    clIcon->setPixmap(icons::make(icons::Name::Release).pixmap(22, 22));
    clIcon->setStyleSheet(QStringLiteral("background-color: rgba(168, 85, 247, 50); "
                                         "border: 1px solid rgba(192, 132, 252, 120); "
                                         "border-radius: 12px;"));

    auto* clTextCol = new QVBoxLayout();
    clTextCol->setSpacing(2);
    auto* clTitle = new QLabel(m_i18n->trKey(QStringLiteral("updates.changelog_header")), clBanner);
    clTitle->setStyleSheet(QStringLiteral("font-family: Georgia, 'Noto Serif', serif; "
                                          "font-weight: 700; font-size: 18px;"));
    auto* clSub = new QLabel(m_i18n->trKey(QStringLiteral("updates.changelog_sub")), clBanner);
    clSub->setObjectName(QStringLiteral("mutedSubtitle"));
    clSub->setWordWrap(true);
    clTextCol->addWidget(clTitle);
    clTextCol->addWidget(clSub);

    clBannerLay->addWidget(clIcon, 0, Qt::AlignVCenter);
    clBannerLay->addLayout(clTextCol, 1);
    lay->addWidget(clBanner);

    m_latestReleaseLbl = new QLabel(page);
    m_latestReleaseLbl->setObjectName(QStringLiteral("latestReleaseBadge"));
    lay->addWidget(m_latestReleaseLbl, 0, Qt::AlignLeft);

    auto* pagination = new QFrame(page);
    pagination->setObjectName(QStringLiteral("changelogPaginationCard"));
    auto* paginationLay = new QHBoxLayout(pagination);
    paginationLay->setContentsMargins(12, 8, 12, 8);
    paginationLay->setSpacing(8);

    m_changelogCountLbl = new QLabel(pagination);
    m_changelogPageLbl = new QLabel(pagination);
    m_changelogPrevBtn = new QPushButton(pagination);
    m_changelogPrevBtn->setObjectName(QStringLiteral("changelogPageArrow"));
    m_changelogPrevBtn->setIcon(icons::make(icons::Name::Previous));
    m_changelogPrevBtn->setIconSize(QSize(14, 14));
    m_changelogPrevBtn->setFixedSize(26, 26);
    m_changelogPrevBtn->setVisible(false);
    m_changelogNextBtn = new QPushButton(pagination);
    m_changelogNextBtn->setObjectName(QStringLiteral("changelogPageArrow"));
    m_changelogNextBtn->setIcon(icons::make(icons::Name::Next));
    m_changelogNextBtn->setIconSize(QSize(14, 14));
    m_changelogNextBtn->setFixedSize(26, 26);
    m_changelogNextBtn->setVisible(false);
    paginationLay->addWidget(m_changelogCountLbl);
    paginationLay->addSpacing(2);
    paginationLay->addWidget(m_changelogPrevBtn);
    paginationLay->addWidget(m_changelogPageLbl);
    paginationLay->addWidget(m_changelogNextBtn);
    paginationLay->addStretch(1);
    auto* perPageLbl = new QLabel(m_i18n->trKey(QStringLiteral("updates.per_page")), pagination);
    perPageLbl->setObjectName(QStringLiteral("mutedSubtitle"));
    paginationLay->addWidget(perPageLbl);

    m_changelogPageSizeGroup = new QButtonGroup(this);
    m_changelogPageSizeGroup->setExclusive(true);
    for (const int pageSize : {3, 5, 10}) {
        auto* pageSizeBtn = new QPushButton(QString::number(pageSize), pagination);
        pageSizeBtn->setObjectName(QStringLiteral("changelogPageSize"));
        pageSizeBtn->setCheckable(true);
        pageSizeBtn->setFixedSize(32, 26);
        pageSizeBtn->setAccessibleName(
            QStringLiteral("%1: %2").arg(perPageLbl->text()).arg(pageSize));
        m_changelogPageSizeGroup->addButton(pageSizeBtn, pageSize);
        paginationLay->addWidget(pageSizeBtn);
        if (pageSize == m_changelogPageSize) {
            pageSizeBtn->setChecked(true);
        }
    }
    lay->addWidget(pagination);

    m_changelogView = new QTextBrowser(page);
    m_changelogView->setOpenExternalLinks(true);
    m_changelogView->setFrameShape(QFrame::NoFrame);
    m_changelogView->setStyleSheet(
        QStringLiteral("QTextBrowser { background: transparent; border: none; padding: 0px; }"));
    m_changelogView->setMinimumHeight(340);
    lay->addWidget(m_changelogView, 1);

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
    connect(m_changelogPrevBtn, &QPushButton::clicked, this, [this]() {
        if (m_changelogPage > 0) {
            --m_changelogPage;
            renderChangelogPage();
        }
    });
    connect(m_changelogNextBtn, &QPushButton::clicked, this, [this]() {
        const int pageCount =
            (m_changelogEntries.size() + m_changelogPageSize - 1) / m_changelogPageSize;
        if (m_changelogPage + 1 < pageCount) {
            ++m_changelogPage;
            renderChangelogPage();
        }
    });
    connect(m_changelogPageSizeGroup, &QButtonGroup::idClicked, this, [this](int pageSize) {
        m_changelogPageSize = pageSize;
        m_changelogPage = 0;
        renderChangelogPage();
    });

    connect(m_updater, &settings::AppUpdater::stateChanged, this,
            &SettingsDialog::refreshUpdatesTab);
    connect(m_updater, &settings::AppUpdater::installProgress, this, [this](int pct) {
        m_updateProgress->show();
        m_updateProgress->setValue(pct);
        m_installUpdateBtn->setText(m_i18n->trKey(QStringLiteral("updates.installing")).arg(pct));
    });
    connect(m_updater, &settings::AppUpdater::checkFailed, this, [this](const QString& err) {
        m_updateOkCard->hide();
        setStatusCardSuccess(m_updateErrCard, false);
        m_updateStatusIcon->setPixmap(icons::make(icons::Name::Warning).pixmap(18, 18));
        m_updateErrCard->show();
        m_updateStatusLbl->setText(err);
    });
    connect(m_updater, &settings::AppUpdater::installFinished, this,
            [this](bool ok, const QString& msg) {
                if (!ok) {
                    m_updateOkCard->hide();
                    setStatusCardSuccess(m_updateErrCard, false);
                    m_updateStatusIcon->setPixmap(icons::make(icons::Name::Warning).pixmap(18, 18));
                    m_updateErrCard->show();
                    m_updateStatusLbl->setText(msg);
                }
                refreshUpdatesTab();
            });

    return wrapInScrollArea(page, this);
}

QWidget* SettingsDialog::buildAboutPage() {
    auto* page = new QWidget(this);
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(24, 20, 24, 20);
    lay->setSpacing(14);

    lay->addWidget(makePageTitleBanner(icons::Name::About,
                                       m_i18n->trKey(QStringLiteral("dlg.settings.about")), page));

    auto* card = makeSectionCard(page);
    auto* cardLay = new QVBoxLayout(card);
    cardLay->setContentsMargins(20, 20, 20, 20);
    cardLay->setSpacing(14);

    auto* top = new QHBoxLayout();
    auto* logo = new QLabel(card);
    logo->setFixedSize(68, 68);
    logo->setPixmap(
        QIcon(settings::AppSettings::iconResourcePath(m_selectedIconStyle)).pixmap(68, 68));

    const settings::BuildInfo build = m_updater->buildInfo();
    auto* infoCol = new QVBoxLayout();
    infoCol->setSpacing(4);

    auto* titleRow = new QHBoxLayout();
    auto* nameLbl = new QLabel(QStringLiteral("MeMiPlayer"), card);
    nameLbl->setStyleSheet(QStringLiteral("font-size: 20px; font-weight: 700;"));
    auto* verBadge = new QLabel(QStringLiteral("v%1").arg(build.version), card);
    verBadge->setObjectName(QStringLiteral("versionBadge"));
    titleRow->addWidget(nameLbl);
    titleRow->addWidget(verBadge);
    if (build.channel == settings::UpdateChannel::Dev) {
        auto* devBadge = new QLabel(QStringLiteral("DEV"), card);
        devBadge->setObjectName(QStringLiteral("devBadge"));
        titleRow->addWidget(devBadge);
    }
    titleRow->addStretch(1);
    infoCol->addLayout(titleRow);

    auto* descLbl = new QLabel(m_i18n->trKey(QStringLiteral("dlg.about.desc")), card);
    descLbl->setWordWrap(true);
    infoCol->addWidget(descLbl);

    auto* stackLbl = new QLabel(
        QStringLiteral("C++20 • Qt %1 • libmpv / FFmpeg • DXVA2 / D3D11VA / VAAPI / VideoToolbox")
            .arg(QString::fromLatin1(qVersion())),
        card);
    stackLbl->setObjectName(QStringLiteral("mutedSubtitle"));
    stackLbl->setWordWrap(true);
    infoCol->addWidget(stackLbl);

    top->addWidget(logo, 0, Qt::AlignTop);
    top->addSpacing(14);
    top->addLayout(infoCol, 1);
    cardLay->addLayout(top);

    auto* formatsBtn =
        new QPushButton(m_i18n->trKey(QStringLiteral("dlg.settings.formats_btn")), card);
    connect(formatsBtn, &QPushButton::clicked, this, &SettingsDialog::formatsRequested);
    cardLay->addWidget(formatsBtn, 0, Qt::AlignLeft);

    lay->addWidget(card);
    lay->addStretch(1);
    return page;
}

bool SettingsDialog::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() == QEvent::MouseButtonPress) {
        auto* mouseEv = static_cast<QMouseEvent*>(event);
        if (mouseEv->button() == Qt::LeftButton) {
            const QString kind = watched->property("cardKind").toString();
            const int val = watched->property("cardValue").toInt();
            if (kind == QStringLiteral("theme")) {
                selectThemePreset(static_cast<settings::ThemePreset>(val), true);
                return true;
            }
            if (kind == QStringLiteral("icon")) {
                selectIconStyle(static_cast<settings::AppIconStyle>(val));
                return true;
            }
            if (kind == QStringLiteral("layout")) {
                selectLayoutMode(static_cast<settings::UiLayoutMode>(val));
                return true;
            }
        }
    }
    return QDialog::eventFilter(watched, event);
}

void SettingsDialog::selectThemePreset(settings::ThemePreset preset, bool livePreview) {
    m_selectedPreset = preset;
    refreshSelectionCards();
    if (livePreview && qApp) {
        settings::ThemeManager::applyTheme(*qApp, m_selectedPreset);
        populateChangelog();
    }
}

void SettingsDialog::selectIconStyle(settings::AppIconStyle style) {
    m_selectedIconStyle = style;
    refreshSelectionCards();
}

void SettingsDialog::selectLayoutMode(settings::UiLayoutMode mode) {
    m_selectedLayoutMode = mode;
    refreshSelectionCards();
}

void SettingsDialog::refreshSelectionCards() {
    for (const auto& card : m_themeCards) {
        setCardSelected(card.frame, card.badge, card.preset == m_selectedPreset);
    }
    for (const auto& card : m_iconCards) {
        setCardSelected(card.frame, card.badge, card.style == m_selectedIconStyle);
    }
    for (const auto& card : m_layoutCards) {
        setCardSelected(card.frame, card.badge, card.mode == m_selectedLayoutMode);
    }
}

void SettingsDialog::setCurrentTab(int index) {
    if (index >= 0 && index < m_stack->count()) {
        m_stack->setCurrentIndex(index);
        if (auto* btn = m_navGroup->button(index)) {
            btn->setChecked(true);
        }
    }
}

void SettingsDialog::refreshUpdatesTab() {
    const bool checking = m_updater->isChecking();
    const bool installing = m_updater->isInstalling();
    const bool installed = m_updater->isInstalledReady();
    const auto info = m_updater->latestInfo();

    const qint64 checkedUnix = m_appSettings->lastUpdateCheckUnix();
    const QString lastCheckedStr =
        checkedUnix > 0
            ? QLocale().toString(QDateTime::fromSecsSinceEpoch(checkedUnix), QLocale::ShortFormat)
            : m_i18n->trKey(QStringLiteral("updates.auto_never"));
    m_autoUpdateDescLbl->setText(
        m_i18n->trKey(QStringLiteral("updates.auto_desc")).arg(lastCheckedStr));

    m_checkUpdatesBtn->setEnabled(!checking && !installing);
    m_checkUpdatesBtn->setText(m_i18n->trKey(checking ? QStringLiteral("updates.checking")
                                                      : QStringLiteral("updates.check_now")));
    m_checkUpdatesBtn->setIcon(icons::make(icons::Name::Refresh));
    if (m_updatesNavBtn) {
        const bool showBadge = m_updater->hasActionableUpdate();
        const QString updateLabel = m_i18n->trKey(QStringLiteral("dlg.settings.updates"));
        m_updatesNavBtn->setText(
            showBadge ? QStringLiteral("%1  ·  %2")
                            .arg(updateLabel, m_i18n->trKey(QStringLiteral("updates.badge")))
                      : updateLabel);
    }

    if (installed) {
        m_updateOkCard->hide();
        setStatusCardSuccess(m_updateErrCard, true);
        m_updateStatusIcon->setPixmap(icons::make(icons::Name::Check).pixmap(18, 18));
        m_updateErrCard->show();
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
        m_updateOkCard->hide();
        m_updateErrCard->hide();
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
        m_updateErrCard->hide();
        m_updateOkCard->show();
    }
}

void SettingsDialog::populateChangelog() {
    const bool includeDev = (m_updater->buildInfo().channel == settings::UpdateChannel::Dev);
    const QString path = QFileInfo::exists(QStringLiteral(":/changelog.json"))
                             ? QStringLiteral(":/changelog.json")
                             : QStringLiteral("data/changelog.json");
    m_changelogEntries = settings::AppUpdater::loadChangelog(path, includeDev, m_i18n->language());

    if (!m_changelogEntries.isEmpty()) {
        const auto& latest = m_changelogEntries.constFirst();
        m_latestReleaseLbl->setText(
            QStringLiteral("v%1  ·  %2")
                .arg(latest.version, latest.codename.isEmpty()
                                         ? m_i18n->trKey(QStringLiteral("updates.latest_badge"))
                                         : latest.codename));
        m_latestReleaseLbl->show();
    } else {
        m_latestReleaseLbl->hide();
    }

    renderChangelogPage();
}

void SettingsDialog::renderChangelogPage() {
    if (!m_changelogView || !m_changelogCountLbl || !m_changelogPageLbl) {
        return;
    }

    const int releaseCount = static_cast<int>(m_changelogEntries.size());
    const int pageCount = qMax(1, (releaseCount + m_changelogPageSize - 1) / m_changelogPageSize);
    m_changelogPage = qBound(0, m_changelogPage, pageCount - 1);
    m_changelogCountLbl->setText(
        m_i18n->trKey(QStringLiteral("updates.releases_count")).arg(releaseCount));
    m_changelogPageLbl->setText(
        m_i18n->trKey(QStringLiteral("updates.page_info")).arg(m_changelogPage + 1).arg(pageCount));
    m_changelogPrevBtn->setVisible(pageCount > 1);
    m_changelogNextBtn->setVisible(pageCount > 1);
    m_changelogPrevBtn->setEnabled(m_changelogPage > 0);
    m_changelogNextBtn->setEnabled(m_changelogPage + 1 < pageCount);

    const bool lightTheme = (m_selectedPreset == settings::ThemePreset::CrystalLight);
    const QString cardBg = lightTheme ? QStringLiteral("#f8f7ff") : QStringLiteral("#1a1230");
    const QString cardBorder = lightTheme ? QStringLiteral("#d8b4fe") : QStringLiteral("#3b2a66");
    const QString titleColor = lightTheme ? QStringLiteral("#1e293b") : QStringLiteral("#f8fafc");
    const QString bodyColor = lightTheme ? QStringLiteral("#334155") : QStringLiteral("#cbd5e1");
    const QString mutedColor = lightTheme ? QStringLiteral("#64748b") : QStringLiteral("#94a3b8");
    const QString verBg = lightTheme ? QStringLiteral("#fce7f3") : QStringLiteral("#3b1538");
    const QString verColor = lightTheme ? QStringLiteral("#be185d") : QStringLiteral("#f472b6");
    const QString latBg = lightTheme ? QStringLiteral("#d1fae5") : QStringLiteral("#0d332a");
    const QString latColor = lightTheme ? QStringLiteral("#047857") : QStringLiteral("#34d399");
    const QString addedColor = lightTheme ? QStringLiteral("#0284c7") : QStringLiteral("#22d3ee");
    const QString changedColor = lightTheme ? QStringLiteral("#7c3aed") : QStringLiteral("#c084fc");
    const QString fixedColor = lightTheme ? QStringLiteral("#059669") : QStringLiteral("#34d399");
    const QString latestBadge =
        m_i18n->trKey(QStringLiteral("updates.latest_badge")).toHtmlEscaped();

    QString html;
    const int start = m_changelogPage * m_changelogPageSize;
    const int end = qMin(start + m_changelogPageSize, releaseCount);
    for (int i = start; i < end; ++i) {
        const auto& entry = m_changelogEntries.at(i);
        const QString latestHtml =
            (i == 0) ? QStringLiteral(" &nbsp;<span style='background-color: %1; color: %2; "
                                      "font-size: 10px; font-weight: 700;'>&nbsp;%3&nbsp;</span>")
                           .arg(latBg, latColor, latestBadge)
                     : QString();
        const QDate parsedDate = QDate::fromString(entry.date, Qt::ISODate);
        const QString date = parsedDate.isValid()
                                 ? QLocale().toString(parsedDate, QLocale::ShortFormat)
                                 : entry.date;
        QString metadata = date.toHtmlEscaped();
        if (!entry.author.isEmpty()) {
            metadata += QStringLiteral(" &nbsp;·&nbsp; %1").arg(entry.author.toHtmlEscaped());
        }

        html +=
            QStringLiteral(
                "<table width='100%' cellspacing='0' cellpadding='14' "
                "style='background-color: %1; border: 1px solid %2; margin-bottom: 10px;'>"
                "<tr><td>"
                "<p style='margin: 0px 0px 5px 0px;'>"
                "<span style='background-color: %3; color: %4; "
                "font-family: monospace; font-weight: 700;'>&nbsp;v%5&nbsp;</span>"
                " &nbsp;<b style='color: %6; font-family: Georgia, serif; "
                "font-size: 18px;'>%7</b>%8"
                "</p>"
                "<p style='margin: 0px 0px 9px 0px; color: %9; font-size: 11px;'>%10</p>")
                .arg(cardBg, cardBorder, verBg, verColor, entry.version.toHtmlEscaped(), titleColor,
                     entry.codename.toHtmlEscaped(), latestHtml, mutedColor, metadata);

        auto appendSection = [&html, &bodyColor](const QString& heading, const QString& color,
                                                 const QStringList& items) {
            if (items.isEmpty()) {
                return;
            }
            html += QStringLiteral("<p style='color: %1; font-weight: 700; font-size: 12px; "
                                   "margin: 7px 0px 3px 0px;'>%2</p>"
                                   "<ul style='margin: 0px 0px 4px 16px; color: %3;'>")
                        .arg(color, heading.toHtmlEscaped(), bodyColor);
            for (const QString& item : items) {
                html += QStringLiteral("<li style='margin-bottom: 2px;'>%1</li>")
                            .arg(item.toHtmlEscaped());
            }
            html += QStringLiteral("</ul>");
        };

        appendSection(m_i18n->trKey(QStringLiteral("updates.release_added")), addedColor,
                      entry.added);
        appendSection(m_i18n->trKey(QStringLiteral("updates.release_changed")), changedColor,
                      entry.changed);
        appendSection(m_i18n->trKey(QStringLiteral("updates.release_fixed")), fixedColor,
                      entry.fixed);
        html += QStringLiteral("</td></tr></table>");
    }

    if (html.isEmpty()) {
        html = QStringLiteral("<p style='color: %1;'>%2</p>")
                   .arg(mutedColor,
                        m_i18n->trKey(QStringLiteral("updates.changelog_empty")).toHtmlEscaped());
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
    m_appSettings->setVolumeOsdPosition(
        static_cast<settings::VolumeOsdPosition>(m_volumeOsdPositionCombo->currentData().toInt()));
    m_appSettings->setThemePreset(m_selectedPreset);
    m_appSettings->setIconStyle(m_selectedIconStyle);
    m_appSettings->setLayoutMode(m_selectedLayoutMode);
    m_appSettings->setHwAccelMode(
        static_cast<engine::HwAccelMode>(m_hwdecCombo->currentData().toInt()));
    m_appSettings->setResumePlaybackEnabled(m_resumeCheck->isChecked());
    m_appSettings->setGaplessPlaybackEnabled(m_gaplessCheck->isChecked());
    m_appSettings->setRememberTrackPreferencesEnabled(m_rememberTracksCheck->isChecked());
    m_appSettings->setAudioVisualizerEnabled(m_visualizerCheck->isChecked());
    m_appSettings->setScreenshotDirectory(m_screenshotDirEdit->text().trimmed());
    m_appSettings->setJellyfinServerUrl(m_jellyfinUrlEdit->text());
    m_appSettings->setNavidromeServerUrl(m_navidromeUrlEdit->text());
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
