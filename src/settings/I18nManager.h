#pragma once

#include "settings/AppSettings.h"

#include <QHash>
#include <QObject>
#include <QString>

namespace memi::settings {

/**
 * @brief Runtime bilingual (Polish / English) localization manager supporting live switching.
 */
class I18nManager final : public QObject {
    Q_OBJECT

  public:
    explicit I18nManager(AppLanguage initialLang = AppLanguage::Polish, QObject* parent = nullptr);

    AppLanguage language() const { return m_language; }
    void setLanguage(AppLanguage lang);

    QString trKey(const QString& key) const;
    static QStringList allKeys();

  signals:
    void languageChanged(memi::settings::AppLanguage lang);

  private:
    static const QHash<QString, QString>& polishTable();
    static const QHash<QString, QString>& englishTable();

    AppLanguage m_language = AppLanguage::Polish;
};

} // namespace memi::settings
