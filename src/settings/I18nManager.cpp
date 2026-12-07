#include "settings/I18nManager.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>

namespace memi::settings {

namespace {

QStringList candidateTranslationPaths(const QString& langCode) {
    const QString fileName = QStringLiteral("%1.json").arg(langCode);
    QStringList paths;

    // 1. User / portable runtime override beside the executable
    if (QCoreApplication::instance()) {
        paths << QDir(QCoreApplication::applicationDirPath())
                     .filePath(QStringLiteral("i18n/%1").arg(fileName));
    }
    // 2. Embedded Qt resource compiled into memiplayer_core
    paths << QStringLiteral(":/i18n/%1").arg(fileName);
    // 3. Relative working-directory fallback (developer runs / standalone test invocations)
    paths << QStringLiteral("resources/i18n/%1").arg(fileName);
#ifdef MEMIPLAYER_SOURCE_DIR
    paths << QDir(QStringLiteral(MEMIPLAYER_SOURCE_DIR))
                 .filePath(QStringLiteral("resources/i18n/%1").arg(fileName));
#endif
    return paths;
}

QHash<QString, QString> loadLanguageTable(const QString& langCode) {
    QHash<QString, QString> table;
    for (const QString& path : candidateTranslationPaths(langCode)) {
        QFile file(path);
        if (!file.exists() || !file.open(QIODevice::ReadOnly)) {
            continue;
        }
        const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
        if (!doc.isObject()) {
            continue;
        }
        const QJsonObject obj = doc.object();
        table.reserve(obj.size());
        for (auto it = obj.constBegin(); it != obj.constEnd(); ++it) {
            if (it.value().isString()) {
                table.insert(it.key(), it.value().toString());
            }
        }
        if (!table.isEmpty()) {
            return table;
        }
    }
    return table;
}

} // namespace

I18nManager::I18nManager(AppLanguage initialLang, QObject* parent)
    : QObject(parent), m_language(initialLang) {}

void I18nManager::setLanguage(AppLanguage lang) {
    if (m_language != lang) {
        m_language = lang;
        emit languageChanged(m_language);
    }
}

QString I18nManager::trKey(const QString& key) const {
    const auto& primary = (m_language == AppLanguage::Polish) ? polishTable() : englishTable();
    if (primary.contains(key)) {
        return primary.value(key);
    }
    const auto& fallback = englishTable();
    return fallback.value(key, key);
}

QStringList I18nManager::allKeys() {
    return englishTable().keys();
}

const QHash<QString, QString>& I18nManager::polishTable() {
    static const QHash<QString, QString> table = loadLanguageTable(QStringLiteral("pl"));
    return table;
}

const QHash<QString, QString>& I18nManager::englishTable() {
    static const QHash<QString, QString> table = loadLanguageTable(QStringLiteral("en"));
    return table;
}

} // namespace memi::settings
