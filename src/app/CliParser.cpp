#include "app/CliParser.h"

namespace memi::app {

namespace {

[[nodiscard]] std::optional<settings::AppLanguage> parseLangCode(const QString& raw) {
    const QString val = raw.toLower();
    if (val == QStringLiteral("pl")) {
        return settings::AppLanguage::Polish;
    }
    if (val == QStringLiteral("en")) {
        return settings::AppLanguage::English;
    }
    return std::nullopt;
}

} // namespace

CliOptions CliParser::parse(const QStringList& arguments) {
    CliOptions opts;
    bool positionalOnly = false;

    for (int i = 1; i < arguments.size(); ++i) {
        const QString& arg = arguments[i];
        if (positionalOnly) {
            opts.inputs.push_back(arg);
            continue;
        }

        if (arg == QStringLiteral("--")) {
            positionalOnly = true;
        } else if (arg == QStringLiteral("-h") || arg == QStringLiteral("--help")) {
            opts.showHelp = true;
        } else if (arg == QStringLiteral("-v") || arg == QStringLiteral("--version")) {
            opts.showVersion = true;
        } else if (arg == QStringLiteral("-f") || arg == QStringLiteral("--fullscreen")) {
            opts.startFullscreen = true;
        } else if (arg == QStringLiteral("-m") || arg == QStringLiteral("--mini")) {
            opts.startMiniPlayer = true;
        } else if (arg == QStringLiteral("-e") || arg == QStringLiteral("--enqueue")) {
            opts.enqueue = true;
        } else if (arg == QStringLiteral("--no-resume")) {
            opts.noResume = true;
        } else if (arg == QStringLiteral("--lang")) {
            if (i + 1 >= arguments.size()) {
                opts.errorMessage = QStringLiteral("Missing value for --lang (expected pl or en).");
                return opts;
            }
            const QString val = arguments[++i];
            const auto lang = parseLangCode(val);
            if (!lang) {
                opts.errorMessage = QStringLiteral("Unsupported language: %1").arg(val);
                return opts;
            }
            opts.languageOverride = *lang;
        } else if (arg.startsWith(QStringLiteral("--lang="))) {
            const QString val = arg.mid(7);
            const auto lang = parseLangCode(val);
            if (!lang) {
                opts.errorMessage = QStringLiteral("Unsupported language: %1").arg(val);
                return opts;
            }
            opts.languageOverride = *lang;
        } else if (arg.startsWith(QLatin1Char('-')) && arg.size() > 1) {
            opts.errorMessage = QStringLiteral("Unknown option: %1").arg(arg);
            return opts;
        } else {
            opts.inputs.push_back(arg);
        }
    }

    return opts;
}

QString CliParser::helpText() {
    return QStringLiteral("Usage: memiplayer [options] [files|urls|playlists...]\n\n"
                          "Options:\n"
                          "  -h, --help          Show this help message and exit\n"
                          "  -v, --version       Show version information and exit\n"
                          "  -f, --fullscreen    Start playback in fullscreen mode\n"
                          "  -m, --mini          Start in compact mini-player mode\n"
                          "  -e, --enqueue       Append inputs to queue instead of replacing\n"
                          "  --no-resume         Do not seek to last remembered position\n"
                          "  --lang <pl|en>      Override interface language\n");
}

} // namespace memi::app
