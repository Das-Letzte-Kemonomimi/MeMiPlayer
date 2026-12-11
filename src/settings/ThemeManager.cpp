#include "settings/ThemeManager.h"

#include <QApplication>

namespace memi::settings {

namespace {

struct ThemePalette {
    QString bgTop;
    QString bgMid;
    QString bgBottom;
    QString textPrimary;
    QString textMuted;
    QString glassPanelBg;
    QString glassCardBg;
    QString glassBorder;
    QString glassHoverBorder;
    QString sidebarBg;
    QString menuBarBg;
    QString menuBg;
    QString inputBg;
    QString btnBg;
    QString btnHoverBg;
    QString btnBorder;
    QString accentStart;
    QString accentMid;
    QString accentEnd;
    QString cardSelectedBorder;
    QString cardSelectedBg;
    QString badgeBg;
    QString badgeBorder;
    QString badgeText;
    QString currentBadgeBg;
    QString currentBadgeText;
    QString devBadgeBg;
    QString devBadgeBorder;
    QString devBadgeText;
    QString grooveBg;
    QString handleFill;
    bool isLight = false;
};

ThemePalette paletteFor(ThemePreset preset) {
    switch (preset) {
    case ThemePreset::TokyoMidnight:
        return {
            QStringLiteral("#060916"),
            QStringLiteral("#0c142c"),
            QStringLiteral("#070d1e"),
            QStringLiteral("#f1f5f9"),
            QStringLiteral("#94a3b8"),
            QStringLiteral("rgba(15, 22, 46, 214)"),
            QStringLiteral("rgba(20, 29, 58, 200)"),
            QStringLiteral("rgba(56, 189, 248, 42)"),
            QStringLiteral("rgba(56, 189, 248, 150)"),
            QStringLiteral("rgba(10, 15, 34, 225)"),
            QStringLiteral("rgba(8, 12, 26, 232)"),
            QStringLiteral("rgba(14, 21, 44, 245)"),
            QStringLiteral("rgba(10, 15, 32, 210)"),
            QStringLiteral("rgba(26, 36, 70, 185)"),
            QStringLiteral("rgba(36, 51, 96, 225)"),
            QStringLiteral("rgba(148, 163, 184, 38)"),
            QStringLiteral("#3b82f6"),
            QStringLiteral("#6366f1"),
            QStringLiteral("#06b6d4"),
            QStringLiteral("#38bdf8"),
            QStringLiteral("rgba(30, 58, 110, 115)"),
            QStringLiteral("rgba(59, 130, 246, 48)"),
            QStringLiteral("rgba(56, 189, 248, 125)"),
            QStringLiteral("#bae6fd"),
            QStringLiteral("rgba(56, 189, 248, 52)"),
            QStringLiteral("#7dd3fc"),
            QStringLiteral("rgba(244, 63, 94, 48)"),
            QStringLiteral("rgba(244, 63, 94, 140)"),
            QStringLiteral("#fda4af"),
            QStringLiteral("rgba(255, 255, 255, 26)"),
            QStringLiteral("#f8fafc"),
            false,
        };
    case ThemePreset::SakuraBlossom:
        return {
            QStringLiteral("#130816"),
            QStringLiteral("#221028"),
            QStringLiteral("#170a1c"),
            QStringLiteral("#fdf2f8"),
            QStringLiteral("#d8b4cb"),
            QStringLiteral("rgba(34, 16, 42, 214)"),
            QStringLiteral("rgba(44, 22, 54, 198)"),
            QStringLiteral("rgba(244, 114, 182, 46)"),
            QStringLiteral("rgba(244, 114, 182, 165)"),
            QStringLiteral("rgba(24, 10, 30, 228)"),
            QStringLiteral("rgba(19, 8, 22, 232)"),
            QStringLiteral("rgba(32, 15, 40, 245)"),
            QStringLiteral("rgba(22, 10, 28, 212)"),
            QStringLiteral("rgba(52, 26, 62, 185)"),
            QStringLiteral("rgba(74, 34, 86, 225)"),
            QStringLiteral("rgba(249, 168, 212, 40)"),
            QStringLiteral("#db2777"),
            QStringLiteral("#ec4899"),
            QStringLiteral("#fb7185"),
            QStringLiteral("#f472b6"),
            QStringLiteral("rgba(110, 32, 74, 120)"),
            QStringLiteral("rgba(236, 72, 153, 46)"),
            QStringLiteral("rgba(244, 114, 182, 130)"),
            QStringLiteral("#fbcfe8"),
            QStringLiteral("rgba(244, 114, 182, 56)"),
            QStringLiteral("#fbcfe8"),
            QStringLiteral("rgba(251, 113, 133, 52)"),
            QStringLiteral("rgba(251, 113, 133, 145)"),
            QStringLiteral("#fecdd3"),
            QStringLiteral("rgba(255, 228, 242, 28)"),
            QStringLiteral("#fff1f2"),
            false,
        };
    case ThemePreset::RetroSynthwave:
        return {
            QStringLiteral("#10061e"),
            QStringLiteral("#1d0b36"),
            QStringLiteral("#140924"),
            QStringLiteral("#f8fafc"),
            QStringLiteral("#c4b5fd"),
            QStringLiteral("rgba(28, 13, 52, 214)"),
            QStringLiteral("rgba(38, 18, 68, 198)"),
            QStringLiteral("rgba(217, 70, 239, 48)"),
            QStringLiteral("rgba(249, 115, 22, 165)"),
            QStringLiteral("rgba(18, 8, 36, 228)"),
            QStringLiteral("rgba(14, 6, 28, 232)"),
            QStringLiteral("rgba(28, 12, 52, 245)"),
            QStringLiteral("rgba(18, 8, 36, 212)"),
            QStringLiteral("rgba(46, 22, 78, 185)"),
            QStringLiteral("rgba(66, 30, 108, 225)"),
            QStringLiteral("rgba(217, 70, 239, 46)"),
            QStringLiteral("#c026d3"),
            QStringLiteral("#f43f5e"),
            QStringLiteral("#f97316"),
            QStringLiteral("#f97316"),
            QStringLiteral("rgba(104, 28, 82, 118)"),
            QStringLiteral("rgba(217, 70, 239, 48)"),
            QStringLiteral("rgba(249, 115, 22, 135)"),
            QStringLiteral("#fed7aa"),
            QStringLiteral("rgba(249, 115, 22, 54)"),
            QStringLiteral("#fed7aa"),
            QStringLiteral("rgba(244, 63, 94, 52)"),
            QStringLiteral("rgba(244, 63, 94, 150)"),
            QStringLiteral("#fda4af"),
            QStringLiteral("rgba(255, 255, 255, 26)"),
            QStringLiteral("#fff7ed"),
            false,
        };
    case ThemePreset::LofiChillroom:
        return {
            QStringLiteral("#100f13"),
            QStringLiteral("#1a181e"),
            QStringLiteral("#121116"),
            QStringLiteral("#f5f5f4"),
            QStringLiteral("#a8a29e"),
            QStringLiteral("rgba(28, 25, 32, 216)"),
            QStringLiteral("rgba(36, 32, 40, 204)"),
            QStringLiteral("rgba(245, 158, 11, 42)"),
            QStringLiteral("rgba(251, 146, 60, 155)"),
            QStringLiteral("rgba(20, 18, 24, 228)"),
            QStringLiteral("rgba(16, 15, 19, 232)"),
            QStringLiteral("rgba(30, 27, 34, 245)"),
            QStringLiteral("rgba(18, 17, 22, 212)"),
            QStringLiteral("rgba(46, 41, 50, 185)"),
            QStringLiteral("rgba(62, 55, 66, 225)"),
            QStringLiteral("rgba(255, 255, 255, 28)"),
            QStringLiteral("#d97706"),
            QStringLiteral("#f59e0b"),
            QStringLiteral("#fb7185"),
            QStringLiteral("#f59e0b"),
            QStringLiteral("rgba(92, 54, 24, 118)"),
            QStringLiteral("rgba(245, 158, 11, 46)"),
            QStringLiteral("rgba(251, 191, 36, 125)"),
            QStringLiteral("#fde68a"),
            QStringLiteral("rgba(245, 158, 11, 54)"),
            QStringLiteral("#fde68a"),
            QStringLiteral("rgba(244, 63, 94, 48)"),
            QStringLiteral("rgba(244, 63, 94, 140)"),
            QStringLiteral("#fda4af"),
            QStringLiteral("rgba(255, 255, 255, 26)"),
            QStringLiteral("#fef3c7"),
            false,
        };
    case ThemePreset::CrystalLight:
        return {
            QStringLiteral("#eef2ff"),
            QStringLiteral("#f5f3ff"),
            QStringLiteral("#ecfeff"),
            QStringLiteral("#151828"),
            QStringLiteral("#475569"),
            QStringLiteral("rgba(255, 255, 255, 218)"),
            QStringLiteral("rgba(255, 255, 255, 232)"),
            QStringLiteral("rgba(124, 92, 255, 58)"),
            QStringLiteral("rgba(147, 51, 234, 175)"),
            QStringLiteral("rgba(245, 243, 255, 235)"),
            QStringLiteral("rgba(255, 255, 255, 215)"),
            QStringLiteral("rgba(252, 252, 255, 245)"),
            QStringLiteral("rgba(255, 255, 255, 235)"),
            QStringLiteral("rgba(255, 255, 255, 225)"),
            QStringLiteral("rgba(243, 232, 255, 245)"),
            QStringLiteral("rgba(15, 23, 42, 34)"),
            QStringLiteral("#9333ea"),
            QStringLiteral("#db2777"),
            QStringLiteral("#06b6d4"),
            QStringLiteral("#9333ea"),
            QStringLiteral("rgba(233, 213, 255, 165)"),
            QStringLiteral("rgba(124, 92, 255, 28)"),
            QStringLiteral("rgba(124, 92, 255, 105)"),
            QStringLiteral("#5b21b6"),
            QStringLiteral("rgba(147, 51, 234, 34)"),
            QStringLiteral("#6b21a8"),
            QStringLiteral("rgba(244, 63, 94, 28)"),
            QStringLiteral("rgba(244, 63, 94, 110)"),
            QStringLiteral("#be123c"),
            QStringLiteral("rgba(15, 23, 42, 32)"),
            QStringLiteral("#ffffff"),
            true,
        };
    case ThemePreset::CyberKitsune:
    default:
        // Signature Auralune Core deep purple/crimson-pink/cyan obsidian palette
        return {
            QStringLiteral("#0a0614"),
            QStringLiteral("#150b28"),
            QStringLiteral("#0c091a"),
            QStringLiteral("#f8fafc"),
            QStringLiteral("#a79ec2"),
            QStringLiteral("rgba(21, 14, 38, 218)"),
            QStringLiteral("rgba(28, 19, 49, 206)"),
            QStringLiteral("rgba(168, 85, 247, 48)"),
            QStringLiteral("rgba(236, 72, 153, 165)"),
            QStringLiteral("rgba(15, 10, 29, 232)"),
            QStringLiteral("rgba(12, 8, 22, 236)"),
            QStringLiteral("rgba(22, 14, 40, 246)"),
            QStringLiteral("rgba(13, 9, 25, 215)"),
            QStringLiteral("rgba(34, 24, 58, 190)"),
            QStringLiteral("rgba(50, 35, 84, 230)"),
            QStringLiteral("rgba(192, 132, 252, 36)"),
            QStringLiteral("#9333ea"),
            QStringLiteral("#ec4899"),
            QStringLiteral("#06b6d4"),
            QStringLiteral("#f43f5e"),
            QStringLiteral("rgba(98, 24, 62, 118)"),
            QStringLiteral("rgba(147, 51, 234, 48)"),
            QStringLiteral("rgba(192, 132, 252, 125)"),
            QStringLiteral("#e9d5ff"),
            QStringLiteral("rgba(244, 63, 94, 54)"),
            QStringLiteral("#fecdd3"),
            QStringLiteral("rgba(244, 63, 94, 48)"),
            QStringLiteral("rgba(244, 63, 94, 140)"),
            QStringLiteral("#fda4af"),
            QStringLiteral("rgba(255, 255, 255, 26)"),
            QStringLiteral("#f8fafc"),
            false,
        };
    }
}

QString renderStyleSheet(const ThemePalette& p) {
    const QString menuSelectedBg = p.isLight ? QStringLiteral("rgba(147, 51, 234, 32)")
                                             : QStringLiteral("rgba(168, 85, 247, 65)");
    const QString menuSelectedText =
        p.isLight ? QStringLiteral("#5b21b6") : QStringLiteral("#ffffff");
    const QString headerSectionBg = p.isLight ? QStringLiteral("rgba(241, 245, 249, 225)")
                                              : QStringLiteral("rgba(28, 20, 48, 220)");
    const QString headerSectionText =
        p.isLight ? QStringLiteral("#334155") : QStringLiteral("#cbd5e1");
    const QString tabUnselectedBg = p.isLight ? QStringLiteral("rgba(248, 250, 252, 180)")
                                              : QStringLiteral("rgba(24, 16, 42, 175)");
    const QString tabSelectedBg = p.isLight ? QStringLiteral("rgba(255, 255, 255, 238)")
                                            : QStringLiteral("rgba(44, 28, 74, 225)");
    const QString btnPressedBg = p.isLight ? QStringLiteral("rgba(226, 232, 240, 220)")
                                           : QStringLiteral("rgba(16, 11, 28, 240)");

    QString qss = QStringLiteral(R"QSS(
        QMainWindow, QDialog {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                stop:0 {{BG_TOP}}, stop:0.5 {{BG_MID}}, stop:1 {{BG_BOTTOM}});
            color: {{TEXT_PRIMARY}};
            font-family: "Outfit", "Inter", "Segoe UI", "Noto Sans", sans-serif;
            font-size: 13px;
        }
        QWidget {
            color: {{TEXT_PRIMARY}};
            font-family: "Outfit", "Inter", "Segoe UI", "Noto Sans", sans-serif;
            font-size: 13px;
        }
        QLabel#mutedSubtitle {
            color: {{TEXT_MUTED}};
            font-size: 12px;
        }
        QLabel#sidebarSectionHeader {
            color: {{TEXT_MUTED}};
            font-family: Georgia, "Noto Serif", serif;
            font-size: 12px;
            font-weight: 700;
            letter-spacing: 1px;
            padding: 9px 10px 3px 10px;
        }
        QWidget#glassPanel, QFrame#glassCard, QFrame#topHeaderCard {
            background-color: {{GLASS_PANEL_BG}};
            border: 1px solid {{GLASS_BORDER}};
            border-radius: 16px;
        }
        QFrame#topHeaderCard {
            border-radius: 18px;
        }
        QStackedWidget#viewportSurface {
            background-color: {{SIDEBAR_BG}};
            border: 1px solid {{GLASS_BORDER}};
            border-radius: 18px;
        }
        QFrame#settingsCard {
            background-color: {{GLASS_CARD_BG}};
            border: 1px solid {{GLASS_BORDER}};
            border-radius: 14px;
        }
        QFrame#settingsSidebar {
            background-color: {{SIDEBAR_BG}};
            border: 1px solid {{GLASS_BORDER}};
            border-radius: 16px;
        }
        QFrame#settingsHeaderBar {
            background-color: {{SIDEBAR_BG}};
            border-bottom: 1px solid {{GLASS_BORDER}};
        }
        QFrame#themeCard, QFrame#iconChoiceCard, QFrame#layoutChoiceCard {
            background-color: {{GLASS_CARD_BG}};
            border: 1px solid {{GLASS_BORDER}};
            border-radius: 12px;
        }
        QFrame#themeCard:hover, QFrame#iconChoiceCard:hover, QFrame#layoutChoiceCard:hover {
            border-color: {{GLASS_HOVER_BORDER}};
            background-color: {{BTN_BG}};
        }
        QFrame#themeCard[selected="true"], QFrame#iconChoiceCard[selected="true"], QFrame#layoutChoiceCard[selected="true"] {
            background-color: {{CARD_SELECTED_BG}};
            border: 2px solid {{CARD_SELECTED_BORDER}};
        }
        QLabel#currentBadge {
            background-color: {{CURRENT_BADGE_BG}};
            color: {{CURRENT_BADGE_TEXT}};
            border: 1px solid {{CARD_SELECTED_BORDER}};
            border-radius: 6px;
            padding: 1px 7px;
            font-size: 11px;
            font-weight: 700;
        }
        QLabel#queueCountBadge {
            background-color: {{CURRENT_BADGE_BG}};
            color: {{CURRENT_BADGE_TEXT}};
            border: 1px solid {{CARD_SELECTED_BORDER}};
            border-radius: 9px;
            padding: 2px 8px;
            font-size: 11px;
            font-weight: 700;
        }
        QLabel#dspPill {
            background-color: {{BADGE_BG}};
            border: 1px solid {{BADGE_BORDER}};
            border-radius: 8px;
            padding: 2px 8px;
            color: {{BADGE_TEXT}};
            font-size: 11px;
            font-weight: 600;
        }
        QScrollArea, QWidget#scrollContents {
            background: transparent;
            border: none;
        }
        QMenuBar {
            background-color: {{MENUBAR_BG}};
            border-bottom: 1px solid {{GLASS_BORDER}};
            padding: 3px 8px;
        }
        QMenuBar::item {
            padding: 4px 10px;
            border-radius: 6px;
        }
        QMenuBar::item:selected, QMenu::item:selected {
            background-color: {{MENU_SELECTED_BG}};
            color: {{MENU_SELECTED_TEXT}};
            border-radius: 6px;
        }
        QMenu {
            background-color: {{MENU_BG}};
            border: 1px solid {{BADGE_BORDER}};
            border-radius: 10px;
            padding: 5px;
        }
        QPushButton, QToolButton {
            background-color: {{BTN_BG}};
            border: 1px solid {{BTN_BORDER}};
            border-radius: 9px;
            padding: 6px 12px;
            color: {{TEXT_PRIMARY}};
        }
        QPushButton:hover, QToolButton:hover {
            background-color: {{BTN_HOVER_BG}};
            border-color: {{GLASS_HOVER_BORDER}};
        }
        QPushButton:pressed, QToolButton:pressed {
            background-color: {{BTN_PRESSED_BG}};
        }
        QPushButton#sidebarNavBtn {
            background-color: transparent;
            border: 1px solid transparent;
            border-radius: 12px;
            padding: 9px 12px;
            text-align: left;
            font-family: Georgia, "Noto Serif", serif;
            font-size: 14px;
            font-weight: 600;
            color: {{TEXT_MUTED}};
        }
        QToolButton#updateBtn:focus {
            border-color: {{ACCENT_MID}};
        }
        QPushButton#sidebarNavBtn:hover {
            background-color: {{BTN_BG}};
            color: {{TEXT_PRIMARY}};
        }
        QPushButton#sidebarNavBtn:checked {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 {{ACCENT_START}}, stop:1 {{ACCENT_MID}});
            color: #ffffff;
            border: 1px solid rgba(255, 255, 255, 70);
        }
        QToolButton#navPill {
            background-color: {{BTN_BG}};
            border: 1px solid {{BTN_BORDER}};
            border-radius: 10px;
            padding: 5px 11px;
            font-size: 12px;
            font-weight: 600;
        }
        QToolButton#transportControlBtn {
            background-color: {{BTN_BG}};
            border: 1px solid {{GLASS_BORDER}};
            border-radius: 12px;
            padding: 5px;
        }
        QToolButton#transportControlBtn:hover {
            background-color: {{BTN_HOVER_BG}};
            border-color: {{GLASS_HOVER_BORDER}};
        }
        QToolButton#transportControlBtn:checked {
            background-color: {{CARD_SELECTED_BG}};
            border-color: {{CARD_SELECTED_BORDER}};
        }
        QFrame#volumeOsd {
            background-color: {{GLASS_PANEL_BG}};
            border: 1px solid {{ACCENT_MID}};
            border-radius: 16px;
        }
        QLabel#volumeOsdPercent {
            color: {{TEXT_PRIMARY}};
            font-size: 16px;
            font-weight: 700;
        }
        QToolButton#bookmarkBtn {
            background-color: {{BTN_BG}};
            color: {{TEXT_PRIMARY}};
            border: 1px solid rgba(245, 158, 11, 120);
            border-radius: 11px;
            padding: 5px 10px;
            font-weight: 600;
        }
        QToolButton#bookmarkBtn:hover {
            background-color: {{BTN_HOVER_BG}};
            border-color: rgba(245, 158, 11, 210);
        }
        QToolButton#bookmarkBtn::menu-button {
            border-left: 1px solid rgba(245, 158, 11, 100);
            width: 18px;
        }
        QToolButton#loopPointA, QToolButton#loopPointB {
            background-color: {{BTN_BG}};
            color: {{TEXT_PRIMARY}};
            border: 1px solid {{BTN_BORDER}};
            border-radius: 10px;
            font-weight: 700;
        }
        QToolButton#loopPointA:checked {
            background-color: {{CARD_SELECTED_BG}};
            border-color: {{ACCENT_START}};
            color: {{TEXT_PRIMARY}};
        }
        QToolButton#loopPointB:checked {
            background-color: {{CARD_SELECTED_BG}};
            border-color: {{ACCENT_END}};
            color: {{TEXT_PRIMARY}};
        }
        QToolButton#loopClearBtn {
            background-color: {{BTN_BG}};
            border: 1px solid {{BTN_BORDER}};
            border-radius: 10px;
        }
        QToolButton#loopClearBtn:hover {
            border-color: {{ACCENT_END}};
            background-color: {{BTN_HOVER_BG}};
        }
        QToolButton:focus, QPushButton:focus, QComboBox:focus, QSlider:focus {
            border-color: {{ACCENT_MID}};
        }
        QToolButton#navPill:checked, QToolButton:checked, QToolButton#formatChip:checked {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 {{ACCENT_START}}, stop:1 {{ACCENT_MID}});
            color: #ffffff;
            border: 1px solid rgba(255, 255, 255, 110);
            font-weight: 600;
        }
        QToolButton#primaryPlayBtn {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 {{ACCENT_START}}, stop:0.65 {{ACCENT_MID}}, stop:1 {{ACCENT_END}});
            color: #ffffff;
            border: 1px solid rgba(255, 255, 255, 120);
            border-radius: 19px;
            font-size: 15px;
            font-weight: 700;
            min-width: 44px;
            min-height: 36px;
            border-radius: 16px;
        }
        QToolButton#primaryPlayBtn:hover {
            border-color: #ffffff;
        }
        QPushButton#primaryCta {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 {{ACCENT_START}}, stop:0.55 {{ACCENT_MID}}, stop:1 {{ACCENT_END}});
            color: #ffffff;
            border: 1px solid rgba(255, 255, 255, 95);
            border-radius: 10px;
            font-weight: 700;
            padding: 7px 16px;
        }
        QPushButton#primaryCta:hover {
            border-color: #ffffff;
        }
)QSS");

    qss += QStringLiteral(R"QSS(
        QToolButton#updateBtn {
            background-color: {{BTN_BG}};
            border: 1px solid {{BTN_BORDER}};
            border-radius: 10px;
            padding: 0px;
            min-width: 32px;
            max-width: 32px;
            min-height: 30px;
            max-height: 30px;
            font-size: 14px;
            font-weight: 700;
            color: {{TEXT_MUTED}};
        }
        QToolButton#updateBtn:hover {
            border-color: {{ACCENT_END}};
            color: {{TEXT_PRIMARY}};
            background-color: {{BTN_HOVER_BG}};
        }
        QToolButton#updateBtn[updateState="available"] {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #10b981, stop:1 #06b6d4);
            color: #ffffff;
            border: 1px solid rgba(167, 243, 208, 220);
        }
        QToolButton#updateBtn[updateState="ready"] {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 {{ACCENT_START}}, stop:1 {{ACCENT_MID}});
            color: #ffffff;
            border: 1px solid rgba(245, 208, 254, 225);
        }
        QFrame#updateOkCard {
            background-color: rgba(16, 185, 129, 30);
            border: 1px solid rgba(16, 185, 129, 110);
            border-radius: 10px;
        }
        QFrame#updateErrCard {
            background-color: rgba(244, 63, 94, 30);
            border: 1px solid rgba(244, 63, 94, 120);
            border-radius: 10px;
        }
        QFrame#updateErrCard[status="success"] {
            background-color: rgba(16, 185, 129, 30);
            border-color: rgba(16, 185, 129, 110);
        }
        QFrame#changelogBannerCard {
            background-color: {{GLASS_CARD_BG}};
            border: 1px solid {{GLASS_BORDER}};
            border-radius: 12px;
        }
        QFrame#changelogPaginationCard {
            background-color: {{GLASS_CARD_BG}};
            border: 1px solid {{GLASS_BORDER}};
            border-radius: 11px;
        }
        QLabel#latestReleaseBadge {
            background-color: {{BADGE_BG}};
            color: {{BADGE_TEXT}};
            border: 1px solid {{BADGE_BORDER}};
            border-radius: 9px;
            padding: 5px 10px;
            font-size: 11px;
            font-weight: 700;
        }
        QPushButton#changelogPageArrow {
            background-color: transparent;
            border: 1px solid transparent;
            border-radius: 7px;
            padding: 2px;
        }
        QPushButton#changelogPageArrow:hover {
            background-color: {{BTN_HOVER_BG}};
            border-color: {{GLASS_HOVER_BORDER}};
        }
        QPushButton#changelogPageSize {
            background-color: transparent;
            border: 1px solid transparent;
            border-radius: 7px;
            padding: 2px 6px;
            font-size: 11px;
        }
        QPushButton#changelogPageSize:checked {
            background-color: {{CARD_SELECTED_BG}};
            border-color: {{CARD_SELECTED_BORDER}};
            color: {{TEXT_PRIMARY}};
            font-weight: 700;
        }
        QLabel#buildMetaLabel {
            color: {{TEXT_MUTED}};
            font-size: 10px;
            font-weight: 700;
            letter-spacing: 0.7px;
        }
        QLabel#buildValueLabel {
            color: {{TEXT_PRIMARY}};
            font-size: 13px;
            font-weight: 700;
        }
        QFrame#buildDivider {
            background-color: {{GLASS_BORDER}};
            max-height: 1px;
            min-height: 1px;
            border: none;
        }
        QFrame#buildDividerV {
            background-color: {{GLASS_BORDER}};
            max-width: 1px;
            min-width: 1px;
            border: none;
        }
        QLabel#versionBadge {
            background-color: {{BADGE_BG}};
            border: 1px solid {{BADGE_BORDER}};
            border-radius: 7px;
            padding: 1px 6px;
            color: {{BADGE_TEXT}};
            font-family: monospace;
            font-size: 10px;
            font-weight: 700;
        }
        QLabel#devBadge {
            background-color: {{DEV_BADGE_BG}};
            border: 1px solid {{DEV_BADGE_BORDER}};
            border-radius: 7px;
            padding: 1px 5px;
            color: {{DEV_BADGE_TEXT}};
            font-size: 9px;
            font-weight: 800;
        }
        QLabel#brandIconBadge {
            background-color: rgba(168, 85, 247, 34);
            border: 1px solid {{BADGE_BORDER}};
            border-radius: 12px;
        }
        QLabel#brandTitle {
            font-family: Georgia, "Noto Serif", serif;
            font-weight: 700;
            font-size: 19px;
            letter-spacing: 0.2px;
            color: {{TEXT_PRIMARY}};
        }
        QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox, QListView, QListWidget, QTableWidget,
        QTextBrowser, QTextEdit {
            background-color: {{INPUT_BG}};
            border: 1px solid {{GLASS_BORDER}};
            border-radius: 9px;
            padding: 5px 8px;
            color: {{TEXT_PRIMARY}};
            selection-background-color: {{ACCENT_START}};
            selection-color: #ffffff;
        }
        QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus {
            border-color: {{ACCENT_MID}};
        }
        QHeaderView::section {
            background-color: {{HEADER_SECTION_BG}};
            color: {{HEADER_SECTION_TEXT}};
            border: 1px solid {{GLASS_BORDER}};
            padding: 6px;
            font-weight: 600;
        }
        QProgressBar {
            background-color: {{INPUT_BG}};
            border: 1px solid {{GLASS_BORDER}};
            border-radius: 7px;
            text-align: center;
            color: {{TEXT_PRIMARY}};
            height: 16px;
        }
        QProgressBar::chunk {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 {{ACCENT_START}}, stop:0.55 {{ACCENT_MID}}, stop:1 {{ACCENT_END}});
            border-radius: 6px;
        }
        QSlider::groove:horizontal {
            height: 6px;
            background: {{GROOVE_BG}};
            border-radius: 3px;
        }
        QSlider::sub-page:horizontal {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 {{ACCENT_START}}, stop:0.65 {{ACCENT_MID}}, stop:1 {{ACCENT_END}});
            border-radius: 3px;
        }
        QSlider::handle:horizontal {
            background: {{HANDLE_FILL}};
            border: 2px solid {{ACCENT_MID}};
            width: 14px;
            height: 14px;
            margin: -4px 0;
            border-radius: 7px;
        }
        QSlider::groove:vertical {
            width: 6px;
            background: {{GROOVE_BG}};
            border-radius: 3px;
        }
        QSlider::add-page:vertical {
            background: qlineargradient(x1:0, y1:1, x2:0, y2:0, stop:0 {{ACCENT_START}}, stop:1 {{ACCENT_MID}});
            border-radius: 3px;
        }
        QSlider::handle:vertical {
            background: {{HANDLE_FILL}};
            border: 2px solid {{ACCENT_MID}};
            height: 14px;
            width: 14px;
            margin: 0 -4px;
            border-radius: 7px;
        }
        QStatusBar {
            background-color: {{MENUBAR_BG}};
            border-top: 1px solid {{GLASS_BORDER}};
            color: {{TEXT_MUTED}};
        }
        QTabWidget::pane {
            background-color: {{GLASS_CARD_BG}};
            border: 1px solid {{GLASS_BORDER}};
            border-radius: 10px;
        }
        QTabBar::tab {
            background-color: {{TAB_UNSELECTED_BG}};
            border: 1px solid {{GLASS_BORDER}};
            padding: 7px 14px;
            margin-right: 4px;
            border-top-left-radius: 8px;
            border-top-right-radius: 8px;
        }
        QTabBar::tab:selected {
            background-color: {{TAB_SELECTED_BG}};
            border-bottom: 2px solid {{ACCENT_MID}};
            color: {{TEXT_PRIMARY}};
            font-weight: 600;
        }
        QScrollBar:vertical {
            background: transparent;
            width: 8px;
            margin: 4px 2px 4px 2px;
        }
        QScrollBar::handle:vertical {
            background: {{GLASS_BORDER}};
            border-radius: 4px;
            min-height: 28px;
        }
        QScrollBar::handle:vertical:hover {
            background: {{ACCENT_MID}};
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,
        QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
            background: transparent;
            height: 0px;
        }
        QScrollBar:horizontal {
            background: transparent;
            height: 8px;
            margin: 2px 4px 2px 4px;
        }
        QScrollBar::handle:horizontal {
            background: {{GLASS_BORDER}};
            border-radius: 4px;
            min-width: 28px;
        }
        QScrollBar::handle:horizontal:hover {
            background: {{ACCENT_MID}};
        }
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal,
        QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal {
            background: transparent;
            width: 0px;
        }
    )QSS");

    const std::array<std::pair<QLatin1StringView, QString>, 37> replacements{{
        {QLatin1StringView("{{BG_TOP}}"), p.bgTop},
        {QLatin1StringView("{{BG_MID}}"), p.bgMid},
        {QLatin1StringView("{{BG_BOTTOM}}"), p.bgBottom},
        {QLatin1StringView("{{TEXT_PRIMARY}}"), p.textPrimary},
        {QLatin1StringView("{{TEXT_MUTED}}"), p.textMuted},
        {QLatin1StringView("{{GLASS_PANEL_BG}}"), p.glassPanelBg},
        {QLatin1StringView("{{GLASS_CARD_BG}}"), p.glassCardBg},
        {QLatin1StringView("{{GLASS_BORDER}}"), p.glassBorder},
        {QLatin1StringView("{{GLASS_HOVER_BORDER}}"), p.glassHoverBorder},
        {QLatin1StringView("{{SIDEBAR_BG}}"), p.sidebarBg},
        {QLatin1StringView("{{MENUBAR_BG}}"), p.menuBarBg},
        {QLatin1StringView("{{MENU_BG}}"), p.menuBg},
        {QLatin1StringView("{{INPUT_BG}}"), p.inputBg},
        {QLatin1StringView("{{BTN_BG}}"), p.btnBg},
        {QLatin1StringView("{{BTN_HOVER_BG}}"), p.btnHoverBg},
        {QLatin1StringView("{{BTN_BORDER}}"), p.btnBorder},
        {QLatin1StringView("{{ACCENT_START}}"), p.accentStart},
        {QLatin1StringView("{{ACCENT_MID}}"), p.accentMid},
        {QLatin1StringView("{{ACCENT_END}}"), p.accentEnd},
        {QLatin1StringView("{{CARD_SELECTED_BORDER}}"), p.cardSelectedBorder},
        {QLatin1StringView("{{CARD_SELECTED_BG}}"), p.cardSelectedBg},
        {QLatin1StringView("{{BADGE_BG}}"), p.badgeBg},
        {QLatin1StringView("{{BADGE_BORDER}}"), p.badgeBorder},
        {QLatin1StringView("{{BADGE_TEXT}}"), p.badgeText},
        {QLatin1StringView("{{CURRENT_BADGE_BG}}"), p.currentBadgeBg},
        {QLatin1StringView("{{CURRENT_BADGE_TEXT}}"), p.currentBadgeText},
        {QLatin1StringView("{{DEV_BADGE_BG}}"), p.devBadgeBg},
        {QLatin1StringView("{{DEV_BADGE_BORDER}}"), p.devBadgeBorder},
        {QLatin1StringView("{{DEV_BADGE_TEXT}}"), p.devBadgeText},
        {QLatin1StringView("{{GROOVE_BG}}"), p.grooveBg},
        {QLatin1StringView("{{HANDLE_FILL}}"), p.handleFill},
        {QLatin1StringView("{{MENU_SELECTED_BG}}"), menuSelectedBg},
        {QLatin1StringView("{{MENU_SELECTED_TEXT}}"), menuSelectedText},
        {QLatin1StringView("{{HEADER_SECTION_BG}}"), headerSectionBg},
        {QLatin1StringView("{{HEADER_SECTION_TEXT}}"), headerSectionText},
        {QLatin1StringView("{{TAB_UNSELECTED_BG}}"), tabUnselectedBg},
        {QLatin1StringView("{{TAB_SELECTED_BG}}"), tabSelectedBg},
    }};
    for (const auto& [token, value] : replacements) {
        qss.replace(token, value);
    }
    qss.replace(QLatin1StringView("{{BTN_PRESSED_BG}}"), btnPressedBg);
    return qss;
}

} // namespace

const QList<ThemeDescriptor>& ThemeManager::availableThemes() {
    static const QList<ThemeDescriptor> kThemes = {
        {ThemePreset::CyberKitsune,
         QStringLiteral("Cyber-Kitsune"),
         QStringLiteral(
             "Signature dark glassmorphism with cosmic purple, crimson rose & neon cyan"),
         QStringLiteral("Flagowy glassmorphism: kosmiczny fiolet, karmazynowy róż i neonowy cyjan"),
         {QStringLiteral("#150b28"), QStringLiteral("#9333ea"), QStringLiteral("#ec4899"),
          QStringLiteral("#06b6d4")},
         false},
        {ThemePreset::TokyoMidnight,
         QStringLiteral("Tokyo Midnight"),
         QStringLiteral("Deep night indigo glass with electric sapphire & cyan glow"),
         QStringLiteral("Głębokie nocne indygo z elektrycznym błękitem i cyjanową poświatą"),
         {QStringLiteral("#0c142c"), QStringLiteral("#3b82f6"), QStringLiteral("#6366f1"),
          QStringLiteral("#06b6d4")},
         false},
        {ThemePreset::SakuraBlossom,
         QStringLiteral("Sakura Blossom"),
         QStringLiteral("Warm velvet plum surface with pastel anime sakura accents"),
         QStringLiteral("Ciepła aksamitna śliwka z pastelowymi akcentami sakury"),
         {QStringLiteral("#221028"), QStringLiteral("#db2777"), QStringLiteral("#f472b6"),
          QStringLiteral("#fb7185")},
         false},
        {ThemePreset::RetroSynthwave,
         QStringLiteral("Retro Synthwave"),
         QStringLiteral("80s Outrun sunset magenta, amber fire and neon grid contrast"),
         QStringLiteral(
             "Klimat lat 80. Outrun: magenta zachodu słońca, bursztyn i neonowy kontrast"),
         {QStringLiteral("#1d0b36"), QStringLiteral("#c026d3"), QStringLiteral("#f43f5e"),
          QStringLiteral("#f97316")},
         false},
        {ThemePreset::LofiChillroom,
         QStringLiteral("Lofi Chillroom"),
         QStringLiteral("Cozy dark studio slate with warm amber lamp & soft coral highlights"),
         QStringLiteral("Przytulny ciemny grafit z ciepłym światłem bursztynowej lampki i koralu"),
         {QStringLiteral("#1a181e"), QStringLiteral("#d97706"), QStringLiteral("#f59e0b"),
          QStringLiteral("#fb7185")},
         false},
        {ThemePreset::CrystalLight,
         QStringLiteral("Crystal Light"),
         QStringLiteral("Bright frosted daylight glassmorphism with crisp lilac & cyan gradients"),
         QStringLiteral("Jasny, matowy glassmorphism z czystym liliowo-cyjanowym gradientem"),
         {QStringLiteral("#eef2ff"), QStringLiteral("#9333ea"), QStringLiteral("#db2777"),
          QStringLiteral("#06b6d4")},
         true},
    };
    return kThemes;
}

const ThemeDescriptor& ThemeManager::descriptorFor(ThemePreset preset) {
    const auto& list = availableThemes();
    for (const auto& t : list) {
        if (t.id == preset) {
            return t;
        }
    }
    return list.first();
}

QString ThemeManager::styleSheetFor(ThemeMode mode) {
    return styleSheetFor(mode == ThemeMode::Light ? ThemePreset::CrystalLight
                                                  : ThemePreset::CyberKitsune);
}

QString ThemeManager::styleSheetFor(ThemePreset preset) {
    return renderStyleSheet(paletteFor(preset));
}

void ThemeManager::applyTheme(QApplication& app, ThemeMode mode) {
    applyTheme(app,
               mode == ThemeMode::Light ? ThemePreset::CrystalLight : ThemePreset::CyberKitsune);
}

void ThemeManager::applyTheme(QApplication& app, ThemePreset preset) {
    app.setStyleSheet(styleSheetFor(preset));
}

} // namespace memi::settings
