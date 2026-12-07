#pragma once

#include <QString>
#include <QStringList>

namespace memi::app {

struct CliOptions {
    bool showHelp = false;
    bool showVersion = false;
    bool startFullscreen = false;
    bool startMiniPlayer = false;
    bool enqueue = false;
    bool noResume = false;
    QString languageOverride; // "", "pl", "en"
    QStringList inputs;
    QString errorMessage;
};

/**
 * @brief Lightweight CLI argument parser supporting media paths, URLs, and player flags.
 */
class CliParser {
  public:
    static CliOptions parse(const QStringList& arguments);
    static QString helpText();
};

} // namespace memi::app
