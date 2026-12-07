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
    Q_DISABLE_COPY_MOVE(I18nManager)

  public:
    explicit I18nManager(AppLanguage initialLang = AppLanguage::English, QObject* parent = nullptr);

    [[nodiscard]] AppLanguage language() const noexcept { return m_language; }
    void setLanguage(AppLanguage lang);

    [[nodiscard]] QString trKey(const QString& key) const;
    [[nodiscard]] static QStringList allKeys();

  signals:
    void languageChanged(memi::settings::AppLanguage lang);

  private:
    static const QHash<QString, QString>& polishTable();
    static const QHash<QString, QString>& englishTable();

    AppLanguage m_language = AppLanguage::English;
};

} // namespace memi::settings
