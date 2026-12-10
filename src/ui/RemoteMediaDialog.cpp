#include "ui/RemoteMediaDialog.h"

#include <QComboBox>
#include <QCryptographicHash>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QNetworkRequest>
#include <QPushButton>
#include <QUrlQuery>
#include <QUuid>
#include <QVBoxLayout>

namespace memi::ui {

namespace {

QString jellyfinAuthorizationHeader() {
    return QStringLiteral("MediaBrowser Client=\"MeMiPlayer\", Device=\"Desktop\", "
                          "DeviceId=\"memiplayer-desktop\", Version=\"%1\"")
        .arg(QStringLiteral(MEMIPLAYER_VERSION_STR));
}

bool successfulResponse(QNetworkReply::NetworkError error, int statusCode) {
    return error == QNetworkReply::NoError && statusCode >= 200 && statusCode < 300;
}

QString jsonString(const QJsonObject& object, const QString& key) {
    return object.value(key).toString().trimmed();
}

} // namespace

RemoteMediaDialog::RemoteMediaDialog(settings::AppSettings* appSettings,
                                     settings::I18nManager* i18n, QWidget* parent)
    : QDialog(parent), m_appSettings(appSettings), m_i18n(i18n) {
    setWindowTitle(m_i18n->trKey(QStringLiteral("remote.title")));
    setMinimumSize(620, 420);
    resize(760, 560);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(20, 18, 20, 16);
    root->setSpacing(12);

    auto* form = new QFormLayout();
    form->setSpacing(10);
    m_providerCombo = new QComboBox(this);
    m_providerCombo->addItem(m_i18n->trKey(QStringLiteral("remote.jellyfin")),
                             static_cast<int>(Provider::Jellyfin));
    m_providerCombo->addItem(m_i18n->trKey(QStringLiteral("remote.navidrome")),
                             static_cast<int>(Provider::Navidrome));
    form->addRow(m_i18n->trKey(QStringLiteral("remote.provider")), m_providerCombo);

    m_serverEdit = new QLineEdit(this);
    m_serverEdit->setPlaceholderText(QStringLiteral("https://server.example.com"));
    form->addRow(m_i18n->trKey(QStringLiteral("remote.server_url")), m_serverEdit);

    m_usernameEdit = new QLineEdit(this);
    m_usernameEdit->setPlaceholderText(m_i18n->trKey(QStringLiteral("remote.username")));
    form->addRow(m_i18n->trKey(QStringLiteral("remote.username")), m_usernameEdit);

    m_passwordEdit = new QLineEdit(this);
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setPlaceholderText(m_i18n->trKey(QStringLiteral("remote.password")));
    form->addRow(m_i18n->trKey(QStringLiteral("remote.password")), m_passwordEdit);
    root->addLayout(form);

    auto* connectionRow = new QHBoxLayout();
    m_connectButton = new QPushButton(m_i18n->trKey(QStringLiteral("remote.connect")), this);
    m_connectButton->setObjectName(QStringLiteral("primaryCta"));
    m_statusLabel = new QLabel(this);
    m_statusLabel->setWordWrap(true);
    m_statusLabel->setObjectName(QStringLiteral("mutedSubtitle"));
    connectionRow->addWidget(m_connectButton);
    connectionRow->addWidget(m_statusLabel, 1);
    root->addLayout(connectionRow);

    auto* searchRow = new QHBoxLayout();
    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText(m_i18n->trKey(QStringLiteral("remote.search_placeholder")));
    m_searchButton = new QPushButton(m_i18n->trKey(QStringLiteral("remote.search")), this);
    searchRow->addWidget(m_searchEdit, 1);
    searchRow->addWidget(m_searchButton);
    root->addLayout(searchRow);

    m_resultsList = new QListWidget(this);
    m_resultsList->setSelectionMode(QAbstractItemView::SingleSelection);
    root->addWidget(m_resultsList, 1);

    auto* actionRow = new QHBoxLayout();
    m_playButton = new QPushButton(m_i18n->trKey(QStringLiteral("remote.play")), this);
    m_queueButton = new QPushButton(m_i18n->trKey(QStringLiteral("remote.queue")), this);
    m_playButton->setEnabled(false);
    m_queueButton->setEnabled(false);
    actionRow->addWidget(m_playButton);
    actionRow->addWidget(m_queueButton);
    actionRow->addStretch(1);
    auto* closeButtons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    closeButtons->button(QDialogButtonBox::Close)
        ->setText(m_i18n->trKey(QStringLiteral("common.close")));
    actionRow->addWidget(closeButtons);
    root->addLayout(actionRow);

    connect(m_providerCombo, &QComboBox::currentIndexChanged, this,
            [this]() { providerChanged(); });
    connect(m_connectButton, &QPushButton::clicked, this, [this]() {
        if (m_authenticated) {
            resetAuthentication();
            return;
        }
        authenticate();
    });
    connect(m_searchButton, &QPushButton::clicked, this, [this]() { search(); });
    connect(m_searchEdit, &QLineEdit::returnPressed, this, [this]() { search(); });
    connect(m_resultsList, &QListWidget::itemSelectionChanged, this, [this]() {
        const bool selected = m_resultsList->currentItem() != nullptr;
        m_playButton->setEnabled(selected && m_authenticated);
        m_queueButton->setEnabled(selected && m_authenticated);
    });
    connect(m_resultsList, &QListWidget::itemDoubleClicked, this,
            [this]() { requestSelectedMedia(false); });
    connect(m_playButton, &QPushButton::clicked, this, [this]() { requestSelectedMedia(false); });
    connect(m_queueButton, &QPushButton::clicked, this, [this]() { requestSelectedMedia(true); });
    connect(closeButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    providerChanged();
}

RemoteMediaDialog::Provider RemoteMediaDialog::provider() const {
    return static_cast<Provider>(m_providerCombo->currentData().toInt());
}

void RemoteMediaDialog::providerChanged() {
    resetAuthentication();
    m_serverEdit->setText(provider() == Provider::Jellyfin ? m_appSettings->jellyfinServerUrl()
                                                           : m_appSettings->navidromeServerUrl());
}

void RemoteMediaDialog::resetAuthentication() {
    m_authenticated = false;
    m_username.clear();
    m_navidromePassword.clear();
    m_jellyfinUserId.clear();
    m_jellyfinToken.clear();
    m_resultsList->clear();
    m_searchButton->setEnabled(false);
    m_searchEdit->setEnabled(false);
    m_playButton->setEnabled(false);
    m_queueButton->setEnabled(false);
    m_connectButton->setText(m_i18n->trKey(QStringLiteral("remote.connect")));
    showStatus({});
}

QUrl RemoteMediaDialog::serverUrl() const {
    QUrl url = QUrl::fromUserInput(m_serverEdit->text().trimmed());
    if (!url.isValid() || url.host().isEmpty() ||
        (url.scheme() != QStringLiteral("http") && url.scheme() != QStringLiteral("https")) ||
        !url.userInfo().isEmpty() || !url.query().isEmpty() || !url.fragment().isEmpty()) {
        return {};
    }

    QString path = url.path();
    if (!path.endsWith(QLatin1Char('/'))) {
        path.append(QLatin1Char('/'));
        url.setPath(path);
    }
    return url;
}

QUrl RemoteMediaDialog::endpoint(const QString& path) const {
    QUrl url = serverUrl();
    return url.resolved(QUrl(path));
}

QUrl RemoteMediaDialog::navidromeUrl(const QString& path, const QString& extraQuery) const {
    QUrl url = endpoint(path);
    const QString salt =
        QUuid::createUuid().toString(QUuid::WithoutBraces).remove(QLatin1Char('-'));
    const QByteArray passwordBytes = m_navidromePassword.toUtf8();
    const QByteArray saltBytes = salt.toLatin1();
    const QByteArray token =
        QCryptographicHash::hash(passwordBytes + saltBytes, QCryptographicHash::Md5).toHex();

    QUrlQuery query;
    query.addQueryItem(QStringLiteral("u"), m_username);
    query.addQueryItem(QStringLiteral("t"), QString::fromLatin1(token));
    query.addQueryItem(QStringLiteral("s"), salt);
    query.addQueryItem(QStringLiteral("v"), QStringLiteral("1.16.1"));
    query.addQueryItem(QStringLiteral("c"), QStringLiteral("MeMiPlayer"));
    query.addQueryItem(QStringLiteral("f"), QStringLiteral("json"));
    if (!extraQuery.isEmpty()) {
        const QUrlQuery extra(extraQuery);
        for (const auto& [key, value] : extra.queryItems(QUrl::FullyDecoded)) {
            query.addQueryItem(key, value);
        }
    }
    url.setQuery(query);
    return url;
}

QString RemoteMediaDialog::streamUrl(const QString& id, const QString& mediaType) const {
    if (provider() == Provider::Jellyfin) {
        const QString path = mediaType == QStringLiteral("Audio")
                                 ? QStringLiteral("Audio/%1/stream").arg(id)
                                 : QStringLiteral("Videos/%1/stream").arg(id);
        QUrl url = endpoint(path);
        QUrlQuery query;
        query.addQueryItem(QStringLiteral("static"), QStringLiteral("true"));
        query.addQueryItem(QStringLiteral("api_key"), m_jellyfinToken);
        url.setQuery(query);
        return url.toString(QUrl::FullyEncoded);
    }

    QUrl url = navidromeUrl(QStringLiteral("rest/stream.view"));
    QUrlQuery query(url);
    query.addQueryItem(QStringLiteral("id"), id);
    url.setQuery(query);
    return url.toString(QUrl::FullyEncoded);
}

void RemoteMediaDialog::authenticate() {
    const QUrl baseUrl = serverUrl();
    if (baseUrl.isEmpty()) {
        showStatus(m_i18n->trKey(QStringLiteral("remote.invalid_server_url")), true);
        return;
    }

    const QString username = m_usernameEdit->text().trimmed();
    const QString password = m_passwordEdit->text();
    if (username.isEmpty() || password.isEmpty()) {
        showStatus(m_i18n->trKey(QStringLiteral("remote.credentials_required")), true);
        return;
    }
    const QString host = baseUrl.host().toLower();
    const bool isLoopback = host == QStringLiteral("localhost") ||
                            host == QStringLiteral("127.0.0.1") || host == QStringLiteral("::1");
    if (baseUrl.scheme() == QStringLiteral("http") && !isLoopback &&
        QMessageBox::warning(this, m_i18n->trKey(QStringLiteral("remote.title")),
                             m_i18n->trKey(QStringLiteral("remote.insecure_http")),
                             QMessageBox::Yes | QMessageBox::No,
                             QMessageBox::No) != QMessageBox::Yes) {
        return;
    }

    m_appSettings->setJellyfinServerUrl(provider() == Provider::Jellyfin
                                            ? m_serverEdit->text()
                                            : m_appSettings->jellyfinServerUrl());
    m_appSettings->setNavidromeServerUrl(provider() == Provider::Navidrome
                                             ? m_serverEdit->text()
                                             : m_appSettings->navidromeServerUrl());
    m_appSettings->sync();
    m_username = username;
    if (provider() == Provider::Navidrome) {
        m_navidromePassword = password;
    }

    showStatus(m_i18n->trKey(QStringLiteral("remote.connecting")));
    setBusy(true);

    QNetworkRequest request;
    QByteArray method;
    QByteArray body;
    if (provider() == Provider::Jellyfin) {
        request = QNetworkRequest(endpoint(QStringLiteral("Users/AuthenticateByName")));
        request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
        request.setRawHeader("X-Emby-Authorization", jellyfinAuthorizationHeader().toUtf8());
        QJsonObject credentials;
        credentials.insert(QStringLiteral("Username"), username);
        credentials.insert(QStringLiteral("Pw"), password);
        body = QJsonDocument(credentials).toJson(QJsonDocument::Compact);
        method = QByteArrayLiteral("POST");
    } else {
        request = QNetworkRequest(navidromeUrl(QStringLiteral("rest/ping.view")));
        method = QByteArrayLiteral("GET");
    }

    sendRequest(request, method, body,
                [this](const QByteArray& response, QNetworkReply::NetworkError error, int status,
                       const QString& errorText) {
                    finishAuthentication(response, error, status, errorText);
                });
}

void RemoteMediaDialog::finishAuthentication(const QByteArray& response,
                                             QNetworkReply::NetworkError error, int statusCode,
                                             const QString& errorText) {
    if (!successfulResponse(error, statusCode)) {
        showStatus(m_i18n->trKey(QStringLiteral("remote.request_failed")).arg(errorText), true);
        return;
    }

    const QJsonDocument document = QJsonDocument::fromJson(response);
    if (provider() == Provider::Jellyfin) {
        const QJsonObject root = document.object();
        const QJsonObject user = root.value(QStringLiteral("User")).toObject();
        m_jellyfinToken = jsonString(root, QStringLiteral("AccessToken"));
        m_jellyfinUserId = jsonString(user, QStringLiteral("Id"));
        if (m_jellyfinToken.isEmpty() || m_jellyfinUserId.isEmpty()) {
            showStatus(m_i18n->trKey(QStringLiteral("remote.authentication_failed")), true);
            return;
        }
    } else {
        const QJsonObject responseObject =
            document.object().value(QStringLiteral("subsonic-response")).toObject();
        if (jsonString(responseObject, QStringLiteral("status")) != QStringLiteral("ok")) {
            showStatus(m_i18n->trKey(QStringLiteral("remote.authentication_failed")), true);
            return;
        }
    }

    m_authenticated = true;
    m_passwordEdit->clear();
    m_connectButton->setText(m_i18n->trKey(QStringLiteral("remote.disconnect")));
    m_searchEdit->setEnabled(true);
    m_searchButton->setEnabled(true);
    showStatus(m_i18n->trKey(QStringLiteral("remote.connected")));
}

void RemoteMediaDialog::search() {
    const QString queryText = m_searchEdit->text().trimmed();
    if (!m_authenticated || queryText.isEmpty()) {
        return;
    }

    showStatus(m_i18n->trKey(QStringLiteral("remote.searching")));
    setBusy(true);

    QNetworkRequest request;
    if (provider() == Provider::Jellyfin) {
        QUrl url = endpoint(QStringLiteral("Users/%1/Items").arg(m_jellyfinUserId));
        QUrlQuery query;
        query.addQueryItem(QStringLiteral("SearchTerm"), queryText);
        query.addQueryItem(QStringLiteral("Recursive"), QStringLiteral("true"));
        query.addQueryItem(QStringLiteral("IncludeItemTypes"),
                           QStringLiteral("Audio,Movie,Episode"));
        query.addQueryItem(QStringLiteral("Limit"), QStringLiteral("50"));
        url.setQuery(query);
        request = QNetworkRequest(url);
        request.setRawHeader("X-Emby-Token", m_jellyfinToken.toUtf8());
    } else {
        QUrl url = navidromeUrl(QStringLiteral("rest/search3.view"));
        QUrlQuery query(url);
        query.addQueryItem(QStringLiteral("query"), queryText);
        query.addQueryItem(QStringLiteral("songCount"), QStringLiteral("50"));
        query.addQueryItem(QStringLiteral("albumCount"), QStringLiteral("0"));
        query.addQueryItem(QStringLiteral("artistCount"), QStringLiteral("0"));
        url.setQuery(query);
        request = QNetworkRequest(url);
    }

    sendRequest(
        request, QByteArrayLiteral("GET"), {},
        [this](const QByteArray& response, QNetworkReply::NetworkError error, int status,
               const QString& errorText) { finishSearch(response, error, status, errorText); });
}

void RemoteMediaDialog::finishSearch(const QByteArray& response, QNetworkReply::NetworkError error,
                                     int statusCode, const QString& errorText) {
    if (!successfulResponse(error, statusCode)) {
        showStatus(m_i18n->trKey(QStringLiteral("remote.request_failed")).arg(errorText), true);
        return;
    }

    const QJsonDocument document = QJsonDocument::fromJson(response);
    if (!document.isObject()) {
        showStatus(m_i18n->trKey(QStringLiteral("remote.invalid_response")), true);
        return;
    }

    m_resultsList->clear();
    if (provider() == Provider::Jellyfin) {
        const QJsonArray items = document.object().value(QStringLiteral("Items")).toArray();
        for (const QJsonValue& value : items) {
            const QJsonObject item = value.toObject();
            const QString id = jsonString(item, QStringLiteral("Id"));
            const QString title = jsonString(item, QStringLiteral("Name"));
            const QString type = jsonString(item, QStringLiteral("Type"));
            if (id.isEmpty() || title.isEmpty()) {
                continue;
            }
            QString subtitle = type;
            const QString year =
                item.value(QStringLiteral("ProductionYear")).toVariant().toString();
            if (!year.isEmpty()) {
                subtitle =
                    subtitle.isEmpty() ? year : QStringLiteral("%1 · %2").arg(subtitle, year);
            }
            addSearchResult(title, subtitle, streamUrl(id, type));
        }
    } else {
        const QJsonObject root =
            document.object().value(QStringLiteral("subsonic-response")).toObject();
        if (jsonString(root, QStringLiteral("status")) != QStringLiteral("ok")) {
            showStatus(m_i18n->trKey(QStringLiteral("remote.search_failed")), true);
            return;
        }
        const QJsonArray songs = root.value(QStringLiteral("searchResult3"))
                                     .toObject()
                                     .value(QStringLiteral("song"))
                                     .toArray();
        for (const QJsonValue& value : songs) {
            const QJsonObject song = value.toObject();
            const QString id = jsonString(song, QStringLiteral("id"));
            const QString title = jsonString(song, QStringLiteral("title"));
            if (id.isEmpty() || title.isEmpty()) {
                continue;
            }
            const QString artist = jsonString(song, QStringLiteral("artist"));
            const QString album = jsonString(song, QStringLiteral("album"));
            addSearchResult(
                title,
                artist.isEmpty()
                    ? album
                    : (album.isEmpty() ? artist : QStringLiteral("%1 · %2").arg(artist, album)),
                streamUrl(id, QStringLiteral("Audio")));
        }
    }

    showStatus(m_resultsList->count() == 0 ? m_i18n->trKey(QStringLiteral("remote.no_results"))
                                           : m_i18n->trKey(QStringLiteral("remote.results_ready")));
}

void RemoteMediaDialog::sendRequest(const QNetworkRequest& request, const QByteArray& method,
                                    const QByteArray& body, ReplyHandler handler) {
    QNetworkReply* reply = method == QByteArrayLiteral("POST") ? m_network.post(request, body)
                                                               : m_network.get(request);
    m_activeReply = reply;
    connect(reply, &QNetworkReply::finished, this, [this, reply, handler = std::move(handler)]() {
        const QByteArray response = reply->readAll();
        const QNetworkReply::NetworkError error = reply->error();
        const int statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QString errorText = reply->errorString();
        reply->deleteLater();
        m_activeReply = nullptr;
        setBusy(false);
        handler(response, error, statusCode, errorText);
    });
}

void RemoteMediaDialog::setBusy(bool busy) {
    m_providerCombo->setEnabled(!busy && !m_authenticated);
    m_serverEdit->setEnabled(!busy && !m_authenticated);
    m_usernameEdit->setEnabled(!busy && !m_authenticated);
    m_passwordEdit->setEnabled(!busy && !m_authenticated);
    m_connectButton->setEnabled(!busy);
    m_searchEdit->setEnabled(!busy && m_authenticated);
    m_searchButton->setEnabled(!busy && m_authenticated);
    const bool selected = !busy && m_authenticated && m_resultsList->currentItem();
    m_playButton->setEnabled(selected);
    m_queueButton->setEnabled(selected);
}

void RemoteMediaDialog::showStatus(const QString& text, bool isError) {
    m_statusLabel->setText(text);
    m_statusLabel->setStyleSheet(isError ? QStringLiteral("color: #fb7185;") : QString{});
}

void RemoteMediaDialog::addSearchResult(const QString& title, const QString& subtitle,
                                        const QString& source) {
    auto* item = new QListWidgetItem(title, m_resultsList);
    item->setData(Qt::UserRole, source);
    item->setData(Qt::UserRole + 1, title);
    item->setToolTip(subtitle.isEmpty() ? title : QStringLiteral("%1\n%2").arg(title, subtitle));
    if (!subtitle.isEmpty()) {
        item->setText(QStringLiteral("%1  —  %2").arg(title, subtitle));
    }
}

void RemoteMediaDialog::requestSelectedMedia(bool enqueue) {
    const QListWidgetItem* item = m_resultsList->currentItem();
    if (!item) {
        return;
    }
    emit mediaRequested(item->data(Qt::UserRole).toString(),
                        item->data(Qt::UserRole + 1).toString(), enqueue);
}

} // namespace memi::ui
