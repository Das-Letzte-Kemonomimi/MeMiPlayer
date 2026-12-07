#include "settings/ThemeManager.h"

#include <QApplication>

namespace memi::settings {

QString ThemeManager::styleSheetFor(ThemeMode mode) {
    if (mode == ThemeMode::Light) {
        return QStringLiteral(R"QSS(
            QMainWindow, QDialog {
                background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                    stop:0 #eef2ff, stop:0.55 #f5f3ff, stop:1 #ecfeff);
                color: #151828;
                font-family: "Outfit", "Inter", "Segoe UI", "Noto Sans", sans-serif;
                font-size: 13px;
            }
            QWidget {
                color: #151828;
                font-family: "Outfit", "Inter", "Segoe UI", "Noto Sans", sans-serif;
                font-size: 13px;
            }
            QWidget#glassPanel, QFrame#glassCard {
                background-color: rgba(255, 255, 255, 210);
                border: 1px solid rgba(124, 92, 255, 55);
                border-radius: 14px;
            }
            QMenuBar {
                background-color: rgba(255, 255, 255, 200);
                border-bottom: 1px solid rgba(15, 23, 42, 24);
                padding: 4px 8px;
            }
            QMenuBar::item {
                padding: 4px 10px;
                border-radius: 6px;
            }
            QMenuBar::item:selected, QMenu::item:selected {
                background-color: rgba(177, 99, 255, 38);
                color: #5b21b6;
                border-radius: 6px;
            }
            QMenu {
                background-color: rgba(252, 252, 255, 242);
                border: 1px solid rgba(177, 99, 255, 85);
                border-radius: 10px;
                padding: 5px;
            }
            QPushButton, QToolButton {
                background-color: rgba(255, 255, 255, 215);
                border: 1px solid rgba(15, 23, 42, 32);
                border-radius: 9px;
                padding: 6px 12px;
                color: #151828;
            }
            QPushButton:hover, QToolButton:hover {
                background-color: rgba(245, 243, 255, 245);
                border-color: #9333ea;
            }
            QToolButton:checked, QToolButton#formatChip:checked {
                background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #9333ea, stop:1 #06b6d4);
                color: #ffffff;
                border: 1px solid rgba(255, 255, 255, 130);
                font-weight: 600;
            }
            QPushButton#primaryCta {
                background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #9333ea, stop:1 #06b6d4);
                color: #ffffff;
                border: 1px solid rgba(255, 255, 255, 110);
                font-weight: 700;
            }
            QPushButton#primaryCta:hover {
                background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #7e22ce, stop:1 #0891b2);
            }
            QToolButton#updateBtn {
                background-color: rgba(255, 255, 255, 210);
                border: 1px solid rgba(15, 23, 42, 32);
                border-radius: 9px;
                padding: 3px 10px;
                margin: 2px 6px;
                font-size: 12px;
                font-weight: 600;
            }
            QToolButton#updateBtn[updateState="available"], QToolButton#updateBtn[updateState="ready"] {
                background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #10b981, stop:1 #06b6d4);
                color: #ffffff;
                border: 1px solid rgba(255, 255, 255, 130);
            }
            QLabel#versionBadge {
                background-color: rgba(124, 92, 255, 28);
                border: 1px solid rgba(124, 92, 255, 95);
                border-radius: 7px;
                padding: 2px 7px;
                color: #5b21b6;
                font-family: monospace;
                font-size: 11px;
                font-weight: 700;
            }
            QLabel#devBadge {
                background-color: rgba(244, 63, 94, 28);
                border: 1px solid rgba(244, 63, 94, 110);
                border-radius: 7px;
                padding: 2px 6px;
                color: #be123c;
                font-size: 10px;
                font-weight: 800;
            }
            QLabel#brandTitle {
                font-weight: 700;
                font-size: 13px;
                color: #151828;
            }
            QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox, QListView, QListWidget, QTableWidget,
            QTextBrowser, QTextEdit {
                background-color: rgba(255, 255, 255, 225);
                border: 1px solid rgba(15, 23, 42, 34);
                border-radius: 8px;
                padding: 5px 8px;
                selection-background-color: #9333ea;
                selection-color: #ffffff;
            }
            QProgressBar {
                background-color: rgba(15, 23, 42, 22);
                border: 1px solid rgba(15, 23, 42, 30);
                border-radius: 7px;
                text-align: center;
                height: 16px;
            }
            QProgressBar::chunk {
                background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #9333ea, stop:1 #06b6d4);
                border-radius: 6px;
            }
            QSlider::groove:horizontal {
                height: 6px;
                background: rgba(15, 23, 42, 32);
                border-radius: 3px;
            }
            QSlider::sub-page:horizontal {
                background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #9333ea, stop:1 #06b6d4);
                border-radius: 3px;
            }
            QSlider::handle:horizontal {
                background: #ffffff;
                border: 2px solid #9333ea;
                width: 14px;
                height: 14px;
                margin: -4px 0;
                border-radius: 7px;
            }
            QStatusBar {
                background-color: rgba(255, 255, 255, 195);
                border-top: 1px solid rgba(15, 23, 42, 24);
                color: #475569;
            }
        )QSS");
    }

    // Auralune-inspired dark obsidian glassmorphism theme (default)
    return QStringLiteral(R"QSS(
        QMainWindow, QDialog {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                stop:0 #090a12, stop:0.5 #0f1224, stop:1 #090b15);
            color: #f8fafc;
            font-family: "Outfit", "Inter", "Segoe UI", "Noto Sans", sans-serif;
            font-size: 13px;
        }
        QWidget {
            color: #f8fafc;
            font-family: "Outfit", "Inter", "Segoe UI", "Noto Sans", sans-serif;
            font-size: 13px;
        }
        QWidget#glassPanel, QFrame#glassCard {
            background-color: rgba(22, 25, 46, 195);
            border: 1px solid rgba(255, 255, 255, 28);
            border-radius: 14px;
        }
        QMenuBar {
            background-color: rgba(13, 15, 28, 225);
            border-bottom: 1px solid rgba(255, 255, 255, 22);
            padding: 4px 8px;
        }
        QMenuBar::item {
            padding: 4px 10px;
            border-radius: 6px;
        }
        QMenuBar::item:selected, QMenu::item:selected {
            background-color: rgba(177, 99, 255, 65);
            color: #ffffff;
            border-radius: 6px;
        }
        QMenu {
            background-color: rgba(18, 20, 36, 242);
            border: 1px solid rgba(177, 99, 255, 95);
            border-radius: 10px;
            padding: 5px;
        }
        QPushButton, QToolButton {
            background-color: rgba(30, 34, 60, 175);
            border: 1px solid rgba(255, 255, 255, 28);
            border-radius: 9px;
            padding: 6px 12px;
            color: #f8fafc;
        }
        QPushButton:hover, QToolButton:hover {
            background-color: rgba(44, 50, 86, 215);
            border-color: rgba(177, 99, 255, 165);
        }
        QPushButton:pressed, QToolButton:pressed {
            background-color: rgba(18, 20, 36, 235);
        }
        QToolButton:checked, QToolButton#formatChip:checked {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #b163ff, stop:1 #06b6d4);
            color: #ffffff;
            border: 1px solid rgba(255, 255, 255, 110);
            font-weight: 600;
        }
        QPushButton#primaryCta {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #b163ff, stop:0.55 #f94462, stop:1 #06b6d4);
            color: #ffffff;
            border: 1px solid rgba(255, 255, 255, 95);
            font-weight: 700;
            padding: 7px 16px;
        }
        QPushButton#primaryCta:hover {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #c084fc, stop:0.55 #fb7185, stop:1 #22d3ee);
        }
        QToolButton#updateBtn {
            background-color: rgba(30, 34, 60, 185);
            border: 1px solid rgba(255, 255, 255, 32);
            border-radius: 9px;
            padding: 3px 10px;
            margin: 2px 6px;
            font-size: 12px;
            font-weight: 600;
            color: #e2e8f0;
        }
        QToolButton#updateBtn:hover {
            border-color: rgba(6, 182, 212, 185);
        }
        QToolButton#updateBtn[updateState="available"], QToolButton#updateBtn[updateState="ready"] {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #10b981, stop:1 #06b6d4);
            color: #ffffff;
            border: 1px solid rgba(255, 255, 255, 120);
        }
        QLabel#versionBadge {
            background-color: rgba(124, 92, 255, 45);
            border: 1px solid rgba(177, 99, 255, 115);
            border-radius: 7px;
            padding: 2px 7px;
            color: #ddd6fe;
            font-family: monospace;
            font-size: 11px;
            font-weight: 700;
        }
        QLabel#devBadge {
            background-color: rgba(249, 68, 98, 45);
            border: 1px solid rgba(249, 68, 98, 135);
            border-radius: 7px;
            padding: 2px 6px;
            color: #fda4af;
            font-size: 10px;
            font-weight: 800;
        }
        QLabel#brandTitle {
            font-weight: 700;
            font-size: 13px;
            color: #f8fafc;
        }
        QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox, QListView, QListWidget, QTableWidget,
        QTextBrowser, QTextEdit {
            background-color: rgba(14, 17, 31, 195);
            border: 1px solid rgba(255, 255, 255, 26);
            border-radius: 8px;
            padding: 5px 8px;
            color: #f8fafc;
            selection-background-color: #b163ff;
            selection-color: #ffffff;
        }
        QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus {
            border-color: rgba(177, 99, 255, 185);
        }
        QHeaderView::section {
            background-color: rgba(24, 28, 50, 210);
            color: #cbd5e1;
            border: 1px solid rgba(255, 255, 255, 18);
            padding: 5px;
        }
        QProgressBar {
            background-color: rgba(14, 17, 31, 200);
            border: 1px solid rgba(255, 255, 255, 26);
            border-radius: 7px;
            text-align: center;
            color: #f8fafc;
            height: 16px;
        }
        QProgressBar::chunk {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #b163ff, stop:0.5 #06b6d4, stop:1 #10b981);
            border-radius: 6px;
        }
        QSlider::groove:horizontal {
            height: 6px;
            background: rgba(255, 255, 255, 28);
            border-radius: 3px;
        }
        QSlider::sub-page:horizontal {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #b163ff, stop:1 #06b6d4);
            border-radius: 3px;
        }
        QSlider::handle:horizontal {
            background: #f8fafc;
            border: 2px solid #b163ff;
            width: 14px;
            height: 14px;
            margin: -4px 0;
            border-radius: 7px;
        }
        QSlider::groove:vertical {
            width: 6px;
            background: rgba(255, 255, 255, 28);
            border-radius: 3px;
        }
        QSlider::add-page:vertical {
            background: qlineargradient(x1:0, y1:1, x2:0, y2:0, stop:0 #b163ff, stop:1 #06b6d4);
            border-radius: 3px;
        }
        QSlider::handle:vertical {
            background: #f8fafc;
            border: 2px solid #b163ff;
            height: 14px;
            width: 14px;
            margin: 0 -4px;
            border-radius: 7px;
        }
        QStatusBar {
            background-color: rgba(13, 15, 28, 215);
            border-top: 1px solid rgba(255, 255, 255, 20);
            color: #94a3b8;
        }
        QTabWidget::pane {
            background-color: rgba(22, 25, 46, 175);
            border: 1px solid rgba(255, 255, 255, 24);
            border-radius: 10px;
        }
        QTabBar::tab {
            background-color: rgba(22, 25, 46, 155);
            border: 1px solid rgba(255, 255, 255, 22);
            padding: 7px 14px;
            margin-right: 4px;
            border-top-left-radius: 8px;
            border-top-right-radius: 8px;
        }
        QTabBar::tab:selected {
            background-color: rgba(38, 43, 76, 225);
            border-bottom: 2px solid #b163ff;
            color: #ffffff;
            font-weight: 600;
        }
    )QSS");
}

void ThemeManager::applyTheme(QApplication& app, ThemeMode mode) {
    app.setStyleSheet(styleSheetFor(mode));
}

} // namespace memi::settings
