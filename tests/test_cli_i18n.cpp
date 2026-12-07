#include "app/CliParser.h"
#include "playlist/PlaylistModel.h"
#include "settings/I18nManager.h"

#include <QtTest>

using namespace memi::app;
using namespace memi::settings;
using namespace memi::playlist;

class TestCliI18n : public QObject {
    Q_OBJECT

  private slots:
    void testCliParserValidAndInvalid() {
        const auto opts = CliParser::parse({
            QStringLiteral("memiplayer"),
            QStringLiteral("--fullscreen"),
            QStringLiteral("--enqueue"),
            QStringLiteral("--no-resume"),
            QStringLiteral("--lang"),
            QStringLiteral("en"),
            QStringLiteral("movie.mkv"),
            QStringLiteral("https://example.com/video.mp4"),
        });
        QVERIFY(opts.errorMessage.isEmpty());
        QVERIFY(opts.startFullscreen);
        QVERIFY(opts.enqueue);
        QVERIFY(opts.noResume);
        QVERIFY(opts.languageOverride.has_value());
        QCOMPARE(*opts.languageOverride, AppLanguage::English);
        QCOMPARE(opts.inputs.size(), 2);

        const auto bad =
            CliParser::parse({QStringLiteral("memiplayer"), QStringLiteral("--bogus")});
        QVERIFY(!bad.errorMessage.isEmpty());
    }

    void testI18nCompleteness() {
        I18nManager i18n(AppLanguage::Polish);
        for (const QString& key : I18nManager::allKeys()) {
            i18n.setLanguage(AppLanguage::Polish);
            QVERIFY2(!i18n.trKey(key).isEmpty(), qPrintable(key));
            QVERIFY2(i18n.trKey(key) != key, qPrintable(key));

            i18n.setLanguage(AppLanguage::English);
            QVERIFY2(!i18n.trKey(key).isEmpty(), qPrintable(key));
            QVERIFY2(i18n.trKey(key) != key, qPrintable(key));
        }
    }

    void testDurationFormatting() {
        QCOMPARE(PlaylistModel::formatDuration(65.0), QStringLiteral("01:05"));
        QCOMPARE(PlaylistModel::formatDuration(3661.0), QStringLiteral("1:01:01"));
        QVERIFY(PlaylistModel::formatDuration(-1.0).isEmpty());
    }
};

QTEST_MAIN(TestCliI18n)
#include "test_cli_i18n.moc"
