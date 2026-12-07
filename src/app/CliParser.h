#pragma once

#include "settings/AppSettings.h"

#include <QString>
#include <QStringList>

#include <optional>

namespace memi::app {

struct CliOptions {
    bool showHelp = false;
    bool showVersion = false;
    bool startFullscreen = false;
    bool startMiniPlayer = false;
    bool enqueue = false;
    bool noResume = false;
    std::optional<settings::AppLanguage> languageOverride;
    QStringList inputs;
    QString errorMessage;
};

/**
 * @brief Lightweight CLI argument parser supporting media paths, URLs, and player flags.
 */
class CliParser {
  public:
    [[nodiscard]] static CliOptions parse(const QStringList& arguments);
    [[nodiscard]] static QString helpText();
};

} // namespace memi::app
