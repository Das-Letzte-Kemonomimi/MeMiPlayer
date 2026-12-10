#pragma once

#include "settings/I18nManager.h"

#include <QHash>
#include <QNetworkAccessManager>
#include <QObject>
#include <QSet>
#include <QSharedPointer>
#include <QTimer>
#include <QUrl>

#include <optional>

class QFile;
class QHostAddress;
class QJsonObject;
class QSslSocket;
class QTcpServer;
class QTcpSocket;
class QUdpSocket;

namespace memi::ui {

struct DlnaRenderer {
    enum class Protocol { Dlna, Chromecast };

    QString id;
    QString name;
    QString serviceType;
    QUrl controlUrl;
    QString host;
    Protocol protocol = Protocol::Dlna;
};

class DlnaCastController final : public QObject {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(DlnaCastController)

  public:
    explicit DlnaCastController(settings::I18nManager* i18n, QObject* parent = nullptr);

    [[nodiscard]] QList<DlnaRenderer> renderers() const;

  public slots:
    void discover();
    void castTo(const QString& rendererId, const QString& mediaSource);
    void stopCast();

  signals:
    void renderersChanged();
    void statusChanged(const QString& message);
    void operationFailed(const QString& message);

  private:
    struct Transfer;

    void readSsdpResponses();
    void loadDeviceDescription(const QUrl& location, const QHostAddress& senderAddress);
    void handleIncomingConnections();
    void handleClientRequest(QTcpSocket* socket);
    void pumpTransfer(QTcpSocket* socket);
    void sendTransportAction(const DlnaRenderer& renderer, const QString& action,
                             const QString& mediaUrl = {});
    void startChromecast(const DlnaRenderer& renderer, const QString& mediaUrl);
    void sendCastMessage(const QString& destination, const QString& nameSpace,
                         const QJsonObject& payload);
    void readCastMessages();
    void handleCastMessage(const QString& source, const QString& destination,
                           const QString& nameSpace, const QByteArray& payload);
    void finishChromecast(const QString& error = {});
    void clearLocalMediaServer();
    [[nodiscard]] QString localMediaUrl(const QString& source, const QHostAddress& rendererAddress);

    settings::I18nManager* m_i18n = nullptr;
    QNetworkAccessManager m_network;
    QUdpSocket* m_ssdpSocket = nullptr;
    QTcpServer* m_httpServer = nullptr;
    QSslSocket* m_castSocket = nullptr;
    QTimer m_discoveryTimer;
    QTimer m_castHeartbeatTimer;
    QHash<QString, DlnaRenderer> m_renderers;
    QHash<QTcpSocket*, QSharedPointer<Transfer>> m_transfers;
    QSet<QString> m_requestedLocations;
    QByteArray m_castBuffer;
    QString m_streamToken;
    QString m_streamSource;
    QString m_castSessionId;
    QString m_castTransportId;
    QString m_castMediaUrl;
    QString m_castTitle;
    QString m_castMimeType;
    bool m_castLaunchRequested = false;
    bool m_castLoadSent = false;
    bool m_castClosing = false;
    quint64 m_castAttemptId = 0;
    int m_castRequestId = 1;
    std::optional<DlnaRenderer> m_activeRenderer;
};

} // namespace memi::ui
