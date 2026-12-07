#pragma once

#include "settings/AppSettings.h"

#include <QList>
#include <QString>

#include <array>

class QApplication;

namespace memi::settings {

/**
 * @brief Visual metadata and swatch preview for a selectable UI theme preset.
 */
struct ThemeDescriptor {
    ThemePreset id = ThemePreset::CyberKitsune;
    QString name;
    QString descriptionEn;
    QString descriptionPl;
    std::array<QString, 4> swatches;
    bool isLight = false;
};

/**
 * @brief Builds and applies Auralune-inspired dark presets and crystal light Qt stylesheets.
 */
class ThemeManager {
  public:
    static const QList<ThemeDescriptor>& availableThemes();
    static const ThemeDescriptor& descriptorFor(ThemePreset preset);

    static QString styleSheetFor(ThemeMode mode);
    static QString styleSheetFor(ThemePreset preset);
    static void applyTheme(QApplication& app, ThemeMode mode);
    static void applyTheme(QApplication& app, ThemePreset preset);
};

} // namespace memi::settings
