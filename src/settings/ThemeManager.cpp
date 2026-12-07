#include "settings/ThemeManager.h"

#include <QApplication>

namespace memi::settings {

QString ThemeManager::styleSheetFor(ThemeMode mode) {
    if (mode == ThemeMode::Light) {
        return QStringLiteral(R"QSS(
            QMainWindow, QDialog, QWidget {
                background-color: #f4f6fb;
                color: #161b26;
                font-family: "Inter", "Segoe UI", "Noto Sans", sans-serif;
                font-size: 13px;
            }
            QMenuBar {
                background-color: #ffffff;
                border-bottom: 1px solid #dfe4ef;
                padding: 2px 6px;
            }
            QMenuBar::item:selected, QMenu::item:selected {
                background-color: #e4e9ff;
                color: #2b3582;
                border-radius: 4px;
            }
            QMenu {
                background-color: #ffffff;
                border: 1px solid #d5dceb;
                padding: 4px;
            }
            QPushButton, QToolButton {
                background-color: #ffffff;
                border: 1px solid #d4dce8;
                border-radius: 7px;
                padding: 5px 10px;
                color: #1a2130;
            }
            QPushButton:hover, QToolButton:hover {
                background-color: #eef2ff;
                border-color: #7c5cff;
            }
            QToolButton:checked {
                background-color: #7c5cff;
                color: #ffffff;
                border-color: #7c5cff;
            }
            QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox, QListView, QTableWidget {
                background-color: #ffffff;
                border: 1px solid #cfd8e8;
                border-radius: 6px;
                padding: 4px 6px;
                selection-background-color: #7c5cff;
                selection-color: #ffffff;
            }
            QSlider::groove:horizontal {
                height: 6px;
                background: #dbe2f0;
                border-radius: 3px;
            }
            QSlider::sub-page:horizontal {
                background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #7c5cff, stop:1 #0ea5e9);
                border-radius: 3px;
            }
            QSlider::handle:horizontal {
                background: #7c5cff;
                width: 14px;
                height: 14px;
                margin: -4px 0;
                border-radius: 7px;
            }
            QStatusBar {
                background-color: #ffffff;
                border-top: 1px solid #dfe4ef;
                color: #4b5565;
            }
        )QSS");
    }

    // Modern dark theme (default)
    return QStringLiteral(R"QSS(
        QMainWindow, QDialog, QWidget {
            background-color: #0e1118;
            color: #e6ebf5;
            font-family: "Inter", "Segoe UI", "Noto Sans", sans-serif;
            font-size: 13px;
        }
        QMenuBar {
            background-color: #131722;
            border-bottom: 1px solid #232a3b;
            padding: 2px 6px;
        }
        QMenuBar::item {
            padding: 4px 10px;
            border-radius: 4px;
        }
        QMenuBar::item:selected, QMenu::item:selected {
            background-color: #283149;
            color: #93c5fd;
        }
        QMenu {
            background-color: #161b28;
            border: 1px solid #2b344a;
            padding: 4px;
        }
        QPushButton, QToolButton {
            background-color: #1a2030;
            border: 1px solid #2b344a;
            border-radius: 7px;
            padding: 5px 10px;
            color: #e6ebf5;
        }
        QPushButton:hover, QToolButton:hover {
            background-color: #242d42;
            border-color: #7c5cff;
        }
        QPushButton:pressed, QToolButton:pressed {
            background-color: #121724;
        }
        QToolButton:checked {
            background-color: #7c5cff;
            color: #ffffff;
            border-color: #9b82ff;
        }
        QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox, QListView, QTableWidget {
            background-color: #141925;
            border: 1px solid #2a3347;
            border-radius: 6px;
            padding: 4px 6px;
            color: #e6ebf5;
            selection-background-color: #7c5cff;
            selection-color: #ffffff;
        }
        QHeaderView::section {
            background-color: #181e2c;
            color: #b7c2d6;
            border: 1px solid #262f42;
            padding: 4px;
        }
        QSlider::groove:horizontal {
            height: 6px;
            background: #252d3f;
            border-radius: 3px;
        }
        QSlider::sub-page:horizontal {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #7c5cff, stop:1 #38bdf8);
            border-radius: 3px;
        }
        QSlider::handle:horizontal {
            background: #e2e8f0;
            border: 2px solid #7c5cff;
            width: 14px;
            height: 14px;
            margin: -4px 0;
            border-radius: 7px;
        }
        QSlider::groove:vertical {
            width: 6px;
            background: #252d3f;
            border-radius: 3px;
        }
        QSlider::add-page:vertical {
            background: #7c5cff;
            border-radius: 3px;
        }
        QSlider::handle:vertical {
            background: #e2e8f0;
            border: 2px solid #7c5cff;
            height: 14px;
            width: 14px;
            margin: 0 -4px;
            border-radius: 7px;
        }
        QStatusBar {
            background-color: #131722;
            border-top: 1px solid #232a3b;
            color: #94a3b8;
        }
        QTabWidget::pane {
            border: 1px solid #262f42;
            border-radius: 6px;
        }
        QTabBar::tab {
            background-color: #161b28;
            border: 1px solid #262f42;
            padding: 6px 14px;
            border-top-left-radius: 6px;
            border-top-right-radius: 6px;
        }
        QTabBar::tab:selected {
            background-color: #222a3d;
            border-bottom-color: #7c5cff;
        }
    )QSS");
}

void ThemeManager::applyTheme(QApplication& app, ThemeMode mode) {
    app.setStyleSheet(styleSheetFor(mode));
}

} // namespace memi::settings
