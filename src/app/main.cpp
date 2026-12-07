#include "app/CliParser.h"
#include "ui/MainWindow.h"

#include <QApplication>
#include <QStringList>
#include <QSurfaceFormat>

#include <clocale>
#include <iostream>

int main(int argc, char* argv[]) {
    QStringList rawArgs;
    rawArgs.reserve(argc);
    for (int i = 0; i < argc; ++i) {
        rawArgs.push_back(QString::fromLocal8Bit(argv[i]));
    }

    const memi::app::CliOptions opts = memi::app::CliParser::parse(rawArgs);
    if (!opts.errorMessage.isEmpty()) {
        std::cerr << opts.errorMessage.toStdString() << "\n\n"
                  << memi::app::CliParser::helpText().toStdString();
        return 2;
    }
    if (opts.showHelp) {
        std::cout << memi::app::CliParser::helpText().toStdString();
        return 0;
    }
    if (opts.showVersion) {
        std::cout << "MeMiPlayer " << MEMIPLAYER_VERSION_STR << "\n";
        return 0;
    }

    // Request OpenGL 3.3 Core / Compatibility cleanly across platforms
    QSurfaceFormat fmt;
    fmt.setDepthBufferSize(24);
    fmt.setStencilBufferSize(8);
    QSurfaceFormat::setDefaultFormat(fmt);

    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral(MEMIPLAYER_APP_NAME));
    app.setOrganizationName(QStringLiteral(MEMIPLAYER_ORG_NAME));
    app.setApplicationVersion(QStringLiteral(MEMIPLAYER_VERSION_STR));

    // libmpv requires LC_NUMERIC="C" after QApplication initialization
    std::setlocale(LC_NUMERIC, "C");

    memi::ui::MainWindow window(opts);
    window.show();
    return app.exec();
}
