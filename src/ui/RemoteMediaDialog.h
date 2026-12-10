#pragma once

#include "settings/AppSettings.h"
#include "settings/I18nManager.h"

#include <QDialog>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPointer>
#include <QUrl>

#include <functional>

class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

namespace memi::ui {

class RemoteMediaDialog final : public QDialog {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(RemoteMediaDialog)

  public:
    RemoteMediaDialog(settings::AppSettings* appSettings, settings::I18nManager* i18n,
                      QWidget* parent = nullptr);

  signals:
    void mediaRequested(const QString& source, const QString& title, bool enqueue);

  private:
    enum class Provider {
        Jellyfin,
        Navidrome,
    };

    using ReplyHandler =
        std::function<void(const QByteArray&, QNetworkReply::NetworkError, int, const QString&)>;

    void providerChanged();
    void authenticate();
    void search();
    void finishAuthentication(const QByteArray& response, QNetworkReply::NetworkError error,
                              int statusCode, const QString& errorText);
    void finishSearch(const QByteArray& response, QNetworkReply::NetworkError error, int statusCode,
                      const QString& errorText);
    void sendRequest(const QNetworkRequest& request, const QByteArray& method,
                     const QByteArray& body, ReplyHandler handler);
    void setBusy(bool busy);
    void resetAuthentication();
    void showStatus(const QString& text, bool isError = false);
    [[nodiscard]] Provider provider() const;
    [[nodiscard]] QUrl serverUrl() const;
    [[nodiscard]] QUrl endpoint(const QString& path) const;
    [[nodiscard]] QUrl navidromeUrl(const QString& path, const QString& extraQuery = {}) const;
    [[nodiscard]] QString streamUrl(const QString& id, const QString& mediaType) const;
    void addSearchResult(const QString& title, const QString& subtitle, const QString& source);
    void requestSelectedMedia(bool enqueue);

    settings::AppSettings* m_appSettings = nullptr;
    settings::I18nManager* m_i18n = nullptr;
    QNetworkAccessManager m_network;
    QPointer<QNetworkReply> m_activeReply;
    QComboBox* m_providerCombo = nullptr;
    QLineEdit* m_serverEdit = nullptr;
    QLineEdit* m_usernameEdit = nullptr;
    QLineEdit* m_passwordEdit = nullptr;
    QPushButton* m_connectButton = nullptr;
    QLineEdit* m_searchEdit = nullptr;
    QPushButton* m_searchButton = nullptr;
    QListWidget* m_resultsList = nullptr;
    QPushButton* m_playButton = nullptr;
    QPushButton* m_queueButton = nullptr;
    QLabel* m_statusLabel = nullptr;
    bool m_authenticated = false;
    QString m_username;
    QString m_navidromePassword;
    QString m_jellyfinUserId;
    QString m_jellyfinToken;
};

} // namespace memi::ui
