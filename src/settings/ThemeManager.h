#pragma once

#include "settings/AppSettings.h"

#include <QString>

class QApplication;

namespace memi::settings {

/**
 * @brief Builds and applies dark (default) and light Qt stylesheets.
 */
class ThemeManager {
  public:
    static QString styleSheetFor(ThemeMode mode);
    static void applyTheme(QApplication& app, ThemeMode mode);
};

} // namespace memi::settings
