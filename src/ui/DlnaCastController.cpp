#include "ui/DlnaCastController.h"
#include "ui/CastV2Protocol.h"

#include <QAbstractSocket>
#include <QFile>
#include <QFileInfo>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMimeDatabase>
#include <QNetworkDatagram>
#include <QNetworkInterface>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QSet>
#include <QSslConfiguration>
#include <QSslSocket>
#include <QTcpServer>
#include <QTcpSocket>
#include <QUdpSocket>
#include <QUrl>
#include <QUuid>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>
#include <QtEndian>

#include <algorithm>
#include <utility>

namespace memi::ui {

struct DlnaCastController::Transfer {
    explicit Transfer(const QString& path) : file(path) {}

    QFile file;
    qint64 remaining = 0;
    QByteArray pending;
    qsizetype pendingOffset = 0;
};

namespace {
constexpr auto kSsdpAddress = "239.255.255.250";
constexpr quint16 kSsdpPort = 1900;
constexpr quint16 kCastPort = 8009;
constexpr quint32 kMaxCastMessageSize = 1024 * 1024;
constexpr qint64 kTransferChunkSize = 64 * 1024;
constexpr qint64 kMaxQueuedBytes = 256 * 1024;
constexpr auto kCastConnectionNamespace = "urn:x-cast:com.google.cast.tp.connection";
constexpr auto kCastHeartbeatNamespace = "urn:x-cast:com.google.cast.tp.heartbeat";
constexpr auto kCastReceiverNamespace = "urn:x-cast:com.google.cast.receiver";
constexpr auto kCastMediaNamespace = "urn:x-cast:com.google.cast.media";
constexpr auto kDefaultMediaReceiverId = "CC1AD845";

QString headerValue(const QByteArray& response, const QByteArray& headerName) {
    const QList<QByteArray> lines = response.split('\n');
    for (const QByteArray& line : lines) {
        const qsizetype separator = line.indexOf(':');
        if (separator > 0 &&
            line.first(separator).trimmed().compare(headerName, Qt::CaseInsensitive) == 0) {
            return QString::fromUtf8(line.mid(separator + 1).trimmed());
        }
    }
    return {};
}

} // namespace

DlnaCastController::DlnaCastController(settings::I18nManager* i18n, QObject* parent)
    : QObject(parent), m_i18n(i18n), m_network(this), m_ssdpSocket(new QUdpSocket(this)),
      m_httpServer(new QTcpServer(this)), m_castSocket(new QSslSocket(this)) {
    connect(m_ssdpSocket, &QUdpSocket::readyRead, this, &DlnaCastController::readSsdpResponses);
    connect(m_httpServer, &QTcpServer::newConnection, this,
            &DlnaCastController::handleIncomingConnections);
    connect(m_castSocket, &QSslSocket::encrypted, this, [this]() {
        sendCastMessage(QStringLiteral("receiver-0"), QString::fromLatin1(kCastConnectionNamespace),
                        QJsonObject{{QStringLiteral("type"), QStringLiteral("CONNECT")}});
        sendCastMessage(QStringLiteral("receiver-0"), QString::fromLatin1(kCastReceiverNamespace),
                        QJsonObject{{QStringLiteral("type"), QStringLiteral("GET_STATUS")}});
        m_castHeartbeatTimer.start(5000);
    });
    connect(m_castSocket, &QSslSocket::readyRead, this, &DlnaCastController::readCastMessages);
    connect(m_castSocket, &QSslSocket::errorOccurred, this, [this](QAbstractSocket::SocketError) {
        if (!m_castClosing && m_castSocket->state() == QAbstractSocket::UnconnectedState) {
            finishChromecast(m_castSocket->errorString());
        }
    });
    connect(&m_castHeartbeatTimer, &QTimer::timeout, this, [this]() {
        if (m_castSocket->isEncrypted()) {
            sendCastMessage(QStringLiteral("receiver-0"),
                            QString::fromLatin1(kCastHeartbeatNamespace),
                            QJsonObject{{QStringLiteral("type"), QStringLiteral("PING")}});
        }
    });
    m_discoveryTimer.setSingleShot(true);
    connect(&m_discoveryTimer, &QTimer::timeout, this, [this]() {
        emit renderersChanged();
        emit statusChanged(m_i18n->trKey(QStringLiteral("dlna.discovery_finished")));
    });
}

QList<DlnaRenderer> DlnaCastController::renderers() const {
    QList<DlnaRenderer> result = m_renderers.values();
    std::sort(result.begin(), result.end(),
              [](const DlnaRenderer& left, const DlnaRenderer& right) {
                  return left.name.localeAwareCompare(right.name) < 0;
              });
    return result;
}

void DlnaCastController::discover() {
    if (m_ssdpSocket->state() == QAbstractSocket::UnconnectedState &&
        !m_ssdpSocket->bind(QHostAddress::AnyIPv4, 0,
                            QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint)) {
        emit operationFailed(m_i18n->trKey(QStringLiteral("dlna.discovery_socket_error"))
                                 .arg(m_ssdpSocket->errorString()));
        return;
    }
    m_renderers.clear();
    m_requestedLocations.clear();
    emit renderersChanged();
    const QByteArray request = "M-SEARCH * HTTP/1.1\r\n"
                               "HOST: 239.255.255.250:1900\r\n"
                               "MAN: \"ssdp:discover\"\r\n"
                               "MX: 2\r\n"
                               "ST: ssdp:all\r\n\r\n";
    if (m_ssdpSocket->writeDatagram(request, QHostAddress(QString::fromLatin1(kSsdpAddress)),
                                    kSsdpPort) < 0) {
        emit operationFailed(m_i18n->trKey(QStringLiteral("dlna.discovery_request_error"))
                                 .arg(m_ssdpSocket->errorString()));
        return;
    }
    m_discoveryTimer.start(5000);
    emit statusChanged(m_i18n->trKey(QStringLiteral("dlna.searching")));
}

void DlnaCastController::readSsdpResponses() {
    while (m_ssdpSocket->hasPendingDatagrams()) {
        const QNetworkDatagram datagram = m_ssdpSocket->receiveDatagram();
        const QByteArray response = datagram.data();
        const QUrl location(headerValue(response, "LOCATION"));
        if (!location.isValid() || location.scheme() != QStringLiteral("http") ||
            location.host().isEmpty() ||
            QHostAddress(location.host()) != datagram.senderAddress() ||
            m_requestedLocations.contains(location.toString())) {
            continue;
        }
        m_requestedLocations.insert(location.toString());
        loadDeviceDescription(location, datagram.senderAddress());
    }
}

void DlnaCastController::loadDeviceDescription(const QUrl& location,
                                               const QHostAddress& senderAddress) {
    QNetworkRequest request(location);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::SameOriginRedirectPolicy);
    QNetworkReply* reply = m_network.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, location, senderAddress]() {
        const QByteArray xml = reply->readAll();
        const QNetworkReply::NetworkError error = reply->error();
        const QString errorText = reply->errorString();
        reply->deleteLater();
        if (error != QNetworkReply::NoError) {
            emit statusChanged(
                m_i18n->trKey(QStringLiteral("dlna.description_error")).arg(errorText));
            return;
        }

        QXmlStreamReader reader(xml);
        QString friendlyName;
        QString manufacturer;
        QString modelName;
        QString serviceType;
        QString controlPath;
        QString selectedService;
        QString selectedControl;
        bool hasDialService = false;
        while (!reader.atEnd()) {
            reader.readNext();
            const QString name = reader.name().toString();
            if (reader.isStartElement()) {
                if (name == QStringLiteral("friendlyName")) {
                    friendlyName = reader.readElementText();
                } else if (name == QStringLiteral("manufacturer")) {
                    manufacturer = reader.readElementText();
                } else if (name == QStringLiteral("modelName")) {
                    modelName = reader.readElementText();
                } else if (name == QStringLiteral("serviceType")) {
                    serviceType = reader.readElementText();
                    hasDialService =
                        hasDialService ||
                        serviceType.contains(QStringLiteral("dial-multiscreen-org:service:dial"),
                                             Qt::CaseInsensitive);
                } else if (name == QStringLiteral("controlURL")) {
                    controlPath = reader.readElementText();
                } else if (name == QStringLiteral("service")) {
                    serviceType.clear();
                    controlPath.clear();
                }
            } else if (reader.isEndElement() && name == QStringLiteral("service") &&
                       serviceType.contains(QStringLiteral("AVTransport"))) {
                selectedService = serviceType;
                selectedControl = controlPath;
            }
        }
        if (reader.hasError()) {
            emit statusChanged(m_i18n->trKey(QStringLiteral("dlna.invalid_description")));
            return;
        }
        if (friendlyName.isEmpty()) {
            return;
        }

        DlnaRenderer renderer;
        renderer.name = friendlyName.trimmed();
        renderer.host = senderAddress.toString();
        if (hasDialService &&
            (manufacturer.contains(QStringLiteral("google"), Qt::CaseInsensitive) ||
             modelName.contains(QStringLiteral("chromecast"), Qt::CaseInsensitive))) {
            renderer.protocol = DlnaRenderer::Protocol::Chromecast;
            renderer.name += QStringLiteral(" (Chromecast)");
            renderer.id = QStringLiteral("cast://%1:%2").arg(renderer.host).arg(kCastPort);
        } else {
            if (selectedService.isEmpty() || selectedControl.isEmpty()) {
                return;
            }
            renderer.serviceType = selectedService;
            renderer.controlUrl = location.resolved(QUrl(selectedControl));
            renderer.id = renderer.controlUrl.toString();
            if (!renderer.controlUrl.isValid() ||
                renderer.controlUrl.scheme() != QStringLiteral("http") ||
                QHostAddress(renderer.controlUrl.host()) != senderAddress ||
                renderer.controlUrl.port(80) != location.port(80)) {
                return;
            }
        }
        m_renderers.insert(renderer.id, renderer);
        emit renderersChanged();
    });
}

QString DlnaCastController::localMediaUrl(const QString& source,
                                          const QHostAddress& rendererAddress) {
    const QFileInfo fileInfo(source);
    if (!fileInfo.isFile() || !fileInfo.isReadable()) {
        emit operationFailed(m_i18n->trKey(QStringLiteral("dlna.unreadable_media")));
        return {};
    }

    if (!m_httpServer->isListening() || m_streamSource != source) {
        if (m_httpServer->isListening()) {
            m_httpServer->close();
        }
        if (!m_httpServer->listen(QHostAddress::AnyIPv4, 0)) {
            emit operationFailed(m_i18n->trKey(QStringLiteral("dlna.server_error"))
                                     .arg(m_httpServer->errorString()));
            return {};
        }
        m_streamSource = source;
        m_streamToken = QUuid::createUuid().toString(QUuid::WithoutBraces);
    }

    QHostAddress fallbackAddress;
    QHostAddress matchingAddress;
    for (const QNetworkInterface& interface : QNetworkInterface::allInterfaces()) {
        if (!(interface.flags() & QNetworkInterface::IsUp) ||
            (interface.flags() & QNetworkInterface::IsLoopBack)) {
            continue;
        }
        for (const QNetworkAddressEntry& entry : interface.addressEntries()) {
            if (entry.ip().protocol() == QAbstractSocket::IPv4Protocol) {
                bool validMask = false;
                const quint32 mask = entry.netmask().toIPv4Address(&validMask);
                if (validMask && entry.ip().isInSubnet(rendererAddress, qPopulationCount(mask))) {
                    matchingAddress = entry.ip();
                    break;
                }
                if (fallbackAddress.isNull()) {
                    fallbackAddress = entry.ip();
                }
            }
        }
        if (!matchingAddress.isNull()) {
            break;
        }
    }
    const QHostAddress mediaHost = matchingAddress.isNull() ? fallbackAddress : matchingAddress;
    if (!mediaHost.isNull()) {
        return QStringLiteral("http://%1:%2/%3")
            .arg(mediaHost.toString())
            .arg(m_httpServer->serverPort())
            .arg(m_streamToken);
    }
    m_httpServer->close();
    m_streamSource.clear();
    m_streamToken.clear();
    emit operationFailed(m_i18n->trKey(QStringLiteral("dlna.no_network_address")));
    return {};
}

void DlnaCastController::castTo(const QString& rendererId, const QString& mediaSource) {
    const auto it = m_renderers.constFind(rendererId);
    if (it == m_renderers.cend()) {
        emit operationFailed(m_i18n->trKey(QStringLiteral("dlna.renderer_unavailable")));
        return;
    }
    const QUrl sourceUrl(mediaSource);
    QString url;
    if (sourceUrl.scheme() == QStringLiteral("http") ||
        sourceUrl.scheme() == QStringLiteral("https")) {
        clearLocalMediaServer();
        url = sourceUrl.toString();
    } else {
        const QString host = it.value().protocol == DlnaRenderer::Protocol::Chromecast
                                 ? it.value().host
                                 : it.value().controlUrl.host();
        url = localMediaUrl(mediaSource, QHostAddress(host));
    }
    if (url.isEmpty()) {
        return;
    }
    if (it.value().protocol == DlnaRenderer::Protocol::Chromecast) {
        startChromecast(it.value(), url);
        return;
    }
    sendTransportAction(it.value(), QStringLiteral("SetAVTransportURI"), url);
}

void DlnaCastController::stopCast() {
    if (m_activeRenderer) {
        if (m_activeRenderer->protocol == DlnaRenderer::Protocol::Chromecast) {
            if (m_castSocket->isEncrypted() && !m_castSessionId.isEmpty() &&
                !m_castTransportId.isEmpty()) {
                sendCastMessage(m_castTransportId, QString::fromLatin1(kCastMediaNamespace),
                                QJsonObject{{QStringLiteral("type"), QStringLiteral("STOP")},
                                            {QStringLiteral("requestId"), m_castRequestId++},
                                            {QStringLiteral("sessionId"), m_castSessionId}});
            }
            if (m_castSocket->isEncrypted()) {
                if (!m_castTransportId.isEmpty()) {
                    sendCastMessage(m_castTransportId,
                                    QString::fromLatin1(kCastConnectionNamespace),
                                    QJsonObject{{QStringLiteral("type"), QStringLiteral("CLOSE")}});
                }
                sendCastMessage(QStringLiteral("receiver-0"),
                                QString::fromLatin1(kCastConnectionNamespace),
                                QJsonObject{{QStringLiteral("type"), QStringLiteral("CLOSE")}});
            }
            m_castClosing = true;
            m_castHeartbeatTimer.stop();
            m_castSocket->disconnectFromHost();
            m_castBuffer.clear();
            m_castSessionId.clear();
            m_castTransportId.clear();
            m_castMediaUrl.clear();
            m_castTitle.clear();
            m_castMimeType.clear();
            m_castLaunchRequested = false;
            m_castLoadSent = false;
            m_activeRenderer.reset();
            clearLocalMediaServer();
            emit statusChanged(m_i18n->trKey(QStringLiteral("dlna.stopped")));
            return;
        }
        sendTransportAction(*m_activeRenderer, QStringLiteral("Stop"));
        return;
    }
    clearLocalMediaServer();
}

void DlnaCastController::startChromecast(const DlnaRenderer& renderer, const QString& mediaUrl) {
    if (!QSslSocket::supportsSsl()) {
        emit operationFailed(m_i18n->trKey(QStringLiteral("dlna.chromecast_tls_unavailable")));
        clearLocalMediaServer();
        return;
    }

    m_castClosing = true;
    m_castHeartbeatTimer.stop();
    m_castSocket->abort();
    m_castClosing = false;
    ++m_castAttemptId;
    m_castBuffer.clear();
    m_castSessionId.clear();
    m_castTransportId.clear();
    m_castMediaUrl = mediaUrl;
    const QFileInfo localFile(m_streamSource);
    const QUrl sourceUrl(mediaUrl);
    m_castTitle = localFile.isFile() ? localFile.fileName() : sourceUrl.fileName();
    if (m_castTitle.isEmpty()) {
        m_castTitle = renderer.name;
    }
    m_castMimeType = localFile.isFile() ? QMimeDatabase().mimeTypeForFile(localFile).name()
                                        : QMimeDatabase().mimeTypeForUrl(sourceUrl).name();
    m_castLaunchRequested = false;
    m_castLoadSent = false;
    m_castRequestId = 1;
    m_activeRenderer = renderer;

    QSslConfiguration configuration = m_castSocket->sslConfiguration();
    configuration.setPeerVerifyMode(QSslSocket::VerifyNone);
    m_castSocket->setSslConfiguration(configuration);
    const quint64 attemptId = m_castAttemptId;
    QTimer::singleShot(20000, this, [this, attemptId]() {
        if (attemptId == m_castAttemptId && m_activeRenderer &&
            m_activeRenderer->protocol == DlnaRenderer::Protocol::Chromecast && !m_castLoadSent) {
            finishChromecast(m_i18n->trKey(QStringLiteral("dlna.chromecast_timeout")));
        }
    });
    m_castSocket->connectToHostEncrypted(renderer.host, kCastPort);
    emit statusChanged(
        m_i18n->trKey(QStringLiteral("dlna.chromecast_connecting")).arg(renderer.name));
}

void DlnaCastController::sendCastMessage(const QString& destination, const QString& nameSpace,
                                         const QJsonObject& payload) {
    if (!m_castSocket->isEncrypted()) {
        return;
    }
    const QByteArray message =
        castv2::encodeMessage({QStringLiteral("sender-0"), destination, nameSpace,
                               QJsonDocument(payload).toJson(QJsonDocument::Compact)});

    QByteArray frame;
    const quint32 size = qToBigEndian(static_cast<quint32>(message.size()));
    frame.append(reinterpret_cast<const char*>(&size), sizeof(size));
    frame.append(message);
    if (m_castSocket->write(frame) < 0) {
        finishChromecast(m_castSocket->errorString());
    }
}

void DlnaCastController::readCastMessages() {
    m_castBuffer.append(m_castSocket->readAll());
    while (m_castBuffer.size() >= 4) {
        const quint32 messageSize =
            qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(m_castBuffer.constData()));
        if (messageSize == 0 || messageSize > kMaxCastMessageSize) {
            finishChromecast(m_i18n->trKey(QStringLiteral("dlna.chromecast_protocol_error")));
            return;
        }
        if (m_castBuffer.size() < static_cast<qsizetype>(messageSize) + 4) {
            return;
        }
        const QByteArray messageBytes = m_castBuffer.mid(4, static_cast<qsizetype>(messageSize));
        m_castBuffer.remove(0, static_cast<qsizetype>(messageSize) + 4);
        const std::optional<castv2::Message> message = castv2::decodeMessage(messageBytes);
        if (!message) {
            finishChromecast(m_i18n->trKey(QStringLiteral("dlna.chromecast_protocol_error")));
            return;
        }
        if (message->payloadType != 0) {
            continue;
        }
        handleCastMessage(message->source, message->destination, message->nameSpace,
                          message->payload);
    }
}

void DlnaCastController::handleCastMessage(const QString& source, const QString& destination,
                                           const QString& nameSpace, const QByteArray& payload) {
    const QJsonDocument document = QJsonDocument::fromJson(payload);
    if (!document.isObject()) {
        return;
    }
    const QJsonObject object = document.object();
    const QString type = object.value(QStringLiteral("type")).toString();
    if (nameSpace == QString::fromLatin1(kCastHeartbeatNamespace) &&
        type == QStringLiteral("PING")) {
        sendCastMessage(source, nameSpace,
                        QJsonObject{{QStringLiteral("type"), QStringLiteral("PONG")}});
        return;
    }
    if (nameSpace == QString::fromLatin1(kCastReceiverNamespace) &&
        type == QStringLiteral("LAUNCH_ERROR")) {
        finishChromecast(m_i18n->trKey(QStringLiteral("dlna.chromecast_launch_error"))
                             .arg(object.value(QStringLiteral("reason")).toString()));
        return;
    }
    if (nameSpace == QString::fromLatin1(kCastMediaNamespace) &&
        type == QStringLiteral("LOAD_FAILED")) {
        finishChromecast(m_i18n->trKey(QStringLiteral("dlna.chromecast_load_error")));
        return;
    }
    if (nameSpace == QString::fromLatin1(kCastMediaNamespace) &&
        type == QStringLiteral("MEDIA_STATUS")) {
        if (!object.value(QStringLiteral("status")).toArray().isEmpty() && m_activeRenderer) {
            emit statusChanged(
                m_i18n->trKey(QStringLiteral("dlna.casting_to")).arg(m_activeRenderer->name));
        }
        return;
    }
    if (nameSpace == QString::fromLatin1(kCastReceiverNamespace) &&
        type == QStringLiteral("RECEIVER_STATUS")) {
        const QJsonArray applications = object.value(QStringLiteral("status"))
                                            .toObject()
                                            .value(QStringLiteral("applications"))
                                            .toArray();
        for (const QJsonValue& value : applications) {
            const QJsonObject application = value.toObject();
            if (application.value(QStringLiteral("appId")).toString() ==
                QString::fromLatin1(kDefaultMediaReceiverId)) {
                m_castSessionId = application.value(QStringLiteral("sessionId")).toString();
                m_castTransportId = application.value(QStringLiteral("transportId")).toString();
                if (!m_castSessionId.isEmpty() && !m_castTransportId.isEmpty() && !m_castLoadSent) {
                    sendCastMessage(
                        m_castTransportId, QString::fromLatin1(kCastConnectionNamespace),
                        QJsonObject{{QStringLiteral("type"), QStringLiteral("CONNECT")}});
                    const int metadataType =
                        m_castMimeType.startsWith(QStringLiteral("audio/")) ? 3 : 0;
                    const QJsonObject metadata{{QStringLiteral("metadataType"), metadataType},
                                               {QStringLiteral("title"), m_castTitle}};
                    const QJsonObject media{
                        {QStringLiteral("contentId"), m_castMediaUrl},
                        {QStringLiteral("streamType"), QStringLiteral("BUFFERED")},
                        {QStringLiteral("contentType"), m_castMimeType},
                        {QStringLiteral("metadata"), metadata}};
                    sendCastMessage(m_castTransportId, QString::fromLatin1(kCastMediaNamespace),
                                    QJsonObject{{QStringLiteral("type"), QStringLiteral("LOAD")},
                                                {QStringLiteral("requestId"), m_castRequestId++},
                                                {QStringLiteral("sessionId"), m_castSessionId},
                                                {QStringLiteral("media"), media},
                                                {QStringLiteral("autoplay"), true}});
                    if (!m_activeRenderer) {
                        return;
                    }
                    m_castLoadSent = true;
                    emit statusChanged(m_i18n->trKey(QStringLiteral("dlna.chromecast_loading"))
                                           .arg(m_activeRenderer->name));
                }
                return;
            }
        }
        if (!m_castLaunchRequested) {
            m_castLaunchRequested = true;
            sendCastMessage(
                QStringLiteral("receiver-0"), QString::fromLatin1(kCastReceiverNamespace),
                QJsonObject{{QStringLiteral("type"), QStringLiteral("LAUNCH")},
                            {QStringLiteral("appId"), QString::fromLatin1(kDefaultMediaReceiverId)},
                            {QStringLiteral("requestId"), m_castRequestId++}});
        }
    }
    Q_UNUSED(destination);
}

void DlnaCastController::finishChromecast(const QString& error) {
    if (!error.isEmpty()) {
        emit operationFailed(error);
    }
    m_castClosing = true;
    m_castHeartbeatTimer.stop();
    m_castSocket->abort();
    m_castBuffer.clear();
    m_castSessionId.clear();
    m_castTransportId.clear();
    m_castMediaUrl.clear();
    m_castTitle.clear();
    m_castMimeType.clear();
    m_castLaunchRequested = false;
    m_castLoadSent = false;
    m_activeRenderer.reset();
    clearLocalMediaServer();
}

void DlnaCastController::clearLocalMediaServer() {
    m_streamSource.clear();
    m_streamToken.clear();
    m_httpServer->close();
    const QList<QTcpSocket*> sockets = m_transfers.keys();
    m_transfers.clear();
    for (QTcpSocket* socket : sockets) {
        socket->disconnectFromHost();
    }
}

void DlnaCastController::sendTransportAction(const DlnaRenderer& renderer, const QString& action,
                                             const QString& mediaUrl) {
    QByteArray body;
    QString metadata;
    if (action == QStringLiteral("SetAVTransportURI")) {
        const QUrl url(mediaUrl);
        const QFileInfo localFile(m_streamSource);
        const QString mimeType = localFile.isFile()
                                     ? QMimeDatabase().mimeTypeForFile(localFile).name()
                                     : QMimeDatabase().mimeTypeForUrl(url).name();
        const QString title = localFile.isFile() ? localFile.fileName() : url.fileName();
        const QString itemClass = mimeType.startsWith(QStringLiteral("audio/"))
                                      ? QStringLiteral("object.item.audioItem.musicTrack")
                                      : QStringLiteral("object.item.videoItem");
        QByteArray didlBytes;
        QXmlStreamWriter didlWriter(&didlBytes);
        didlWriter.writeStartElement(QStringLiteral("DIDL-Lite"));
        didlWriter.writeDefaultNamespace(
            QStringLiteral("urn:schemas-upnp-org:metadata-1-0/DIDL-Lite/"));
        didlWriter.writeNamespace(QStringLiteral("http://purl.org/dc/elements/1.1/"),
                                  QStringLiteral("dc"));
        didlWriter.writeNamespace(QStringLiteral("urn:schemas-upnp-org:metadata-1-0/upnp/"),
                                  QStringLiteral("upnp"));
        didlWriter.writeStartElement(QStringLiteral("item"));
        didlWriter.writeAttribute(QStringLiteral("id"), QStringLiteral("1"));
        didlWriter.writeAttribute(QStringLiteral("parentID"), QStringLiteral("0"));
        didlWriter.writeAttribute(QStringLiteral("restricted"), QStringLiteral("1"));
        didlWriter.writeTextElement(QStringLiteral("dc:title"), title);
        didlWriter.writeTextElement(QStringLiteral("upnp:class"), itemClass);
        didlWriter.writeStartElement(QStringLiteral("res"));
        didlWriter.writeAttribute(QStringLiteral("protocolInfo"),
                                  QStringLiteral("http-get:*:%1:*").arg(mimeType));
        didlWriter.writeCharacters(mediaUrl);
        didlWriter.writeEndElement();
        didlWriter.writeEndElement();
        didlWriter.writeEndElement();
        metadata = QString::fromUtf8(didlBytes);
    }

    QXmlStreamWriter writer(&body);
    writer.setAutoFormatting(true);
    writer.writeStartElement(QStringLiteral("s:Envelope"));
    writer.writeNamespace(QStringLiteral("http://schemas.xmlsoap.org/soap/envelope/"),
                          QStringLiteral("s"));
    writer.writeAttribute(QStringLiteral("s:encodingStyle"),
                          QStringLiteral("http://schemas.xmlsoap.org/soap/encoding/"));
    writer.writeStartElement(QStringLiteral("s:Body"));
    writer.writeStartElement(QStringLiteral("u:%1").arg(action));
    writer.writeAttribute(QStringLiteral("xmlns:u"), renderer.serviceType);
    writer.writeTextElement(QStringLiteral("InstanceID"), QStringLiteral("0"));
    if (action == QStringLiteral("SetAVTransportURI")) {
        writer.writeTextElement(QStringLiteral("CurrentURI"), mediaUrl);
        writer.writeTextElement(QStringLiteral("CurrentURIMetaData"), metadata);
    }
    writer.writeEndElement();
    writer.writeEndElement();
    writer.writeEndElement();

    QNetworkRequest request(renderer.controlUrl);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::SameOriginRedirectPolicy);
    request.setHeader(QNetworkRequest::ContentTypeHeader,
                      QStringLiteral("text/xml; charset=\"utf-8\""));
    request.setRawHeader("SOAPAction",
                         QStringLiteral("\"%1#%2\"").arg(renderer.serviceType, action).toUtf8());
    QNetworkReply* reply = m_network.post(request, body);
    connect(reply, &QNetworkReply::finished, this, [this, reply, renderer, action]() {
        const QNetworkReply::NetworkError error = reply->error();
        const QString errorText = reply->errorString();
        const int statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        reply->deleteLater();
        if (error != QNetworkReply::NoError || statusCode < 200 || statusCode >= 300) {
            emit operationFailed(
                m_i18n->trKey(QStringLiteral("dlna.action_error")).arg(action, errorText));
            return;
        }
        if (action == QStringLiteral("SetAVTransportURI")) {
            sendTransportAction(renderer, QStringLiteral("Play"));
        } else if (action == QStringLiteral("Play")) {
            m_activeRenderer = renderer;
            emit statusChanged(m_i18n->trKey(QStringLiteral("dlna.casting_to")).arg(renderer.name));
        } else if (action == QStringLiteral("Stop")) {
            m_activeRenderer.reset();
            m_streamSource.clear();
            m_streamToken.clear();
            m_httpServer->close();
            const QList<QTcpSocket*> sockets = m_transfers.keys();
            m_transfers.clear();
            for (QTcpSocket* socket : sockets) {
                socket->disconnectFromHost();
            }
            emit statusChanged(m_i18n->trKey(QStringLiteral("dlna.stopped")));
        } else {
            emit statusChanged(m_i18n->trKey(QStringLiteral("dlna.action_complete")));
        }
    });
}

void DlnaCastController::handleIncomingConnections() {
    while (m_httpServer->hasPendingConnections()) {
        QTcpSocket* socket = m_httpServer->nextPendingConnection();
        connect(socket, &QTcpSocket::readyRead, this,
                [this, socket]() { handleClientRequest(socket); });
        connect(socket, &QTcpSocket::bytesWritten, this,
                [this, socket](qint64) { pumpTransfer(socket); });
        connect(socket, &QTcpSocket::disconnected, this, [this, socket]() {
            m_transfers.remove(socket);
            socket->deleteLater();
        });
    }
}

void DlnaCastController::handleClientRequest(QTcpSocket* socket) {
    if (m_transfers.contains(socket) || !socket->canReadLine() ||
        !socket->peek(socket->bytesAvailable()).contains("\r\n\r\n")) {
        return;
    }
    const QByteArray requestLine = socket->readLine().trimmed();
    const QList<QByteArray> requestParts = requestLine.split(' ');
    if (requestParts.size() != 3 || requestParts.at(0) != "GET") {
        socket->write("HTTP/1.1 405 Method Not Allowed\r\nConnection: close\r\n\r\n");
        socket->disconnectFromHost();
        return;
    }
    QByteArray rangeHeader;
    while (socket->canReadLine()) {
        const QByteArray line = socket->readLine().trimmed();
        const qsizetype separator = line.indexOf(':');
        if (separator > 0 && line.first(separator).compare("Range", Qt::CaseInsensitive) == 0) {
            rangeHeader = line.mid(separator + 1).trimmed();
        }
        if (line.isEmpty()) {
            break;
        }
    }
    if (QString::fromUtf8(requestParts.at(1)).mid(1) != m_streamToken) {
        socket->write("HTTP/1.1 404 Not Found\r\nConnection: close\r\n\r\n");
        socket->disconnectFromHost();
        return;
    }

    auto transfer = QSharedPointer<Transfer>::create(m_streamSource);
    if (!transfer->file.open(QIODevice::ReadOnly)) {
        socket->write("HTTP/1.1 404 Not Found\r\nConnection: close\r\n\r\n");
        socket->disconnectFromHost();
        return;
    }
    const qint64 fileSize = transfer->file.size();
    qint64 start = 0;
    qint64 end = fileSize - 1;
    bool partial = false;
    if (!rangeHeader.isEmpty()) {
        static const QRegularExpression rangeExpression(QStringLiteral("^bytes=(\\d*)-(\\d*)$"));
        const QRegularExpressionMatch match =
            rangeExpression.match(QString::fromLatin1(rangeHeader));
        if (!match.hasMatch() || (match.captured(1).isEmpty() && match.captured(2).isEmpty())) {
            socket->write("HTTP/1.1 416 Range Not Satisfiable\r\nConnection: close\r\n\r\n");
            socket->disconnectFromHost();
            return;
        }
        if (match.captured(1).isEmpty()) {
            const qint64 suffixSize = match.captured(2).toLongLong();
            start = qMax<qint64>(0, fileSize - suffixSize);
        } else {
            start = match.captured(1).toLongLong();
            if (!match.captured(2).isEmpty()) {
                end = qMin(end, match.captured(2).toLongLong());
            }
        }
        if (start >= fileSize || end < start) {
            socket->write("HTTP/1.1 416 Range Not Satisfiable\r\nConnection: close\r\n\r\n");
            socket->disconnectFromHost();
            return;
        }
        partial = true;
    }
    if (!transfer->file.seek(start)) {
        socket->write("HTTP/1.1 500 Internal Server Error\r\nConnection: close\r\n\r\n");
        socket->disconnectFromHost();
        return;
    }
    transfer->remaining = end - start + 1;

    const QByteArray mimeType = QMimeDatabase().mimeTypeForFile(m_streamSource).name().toLatin1();
    QByteArray headers = partial ? "HTTP/1.1 206 Partial Content\r\n" : "HTTP/1.1 200 OK\r\n";
    headers += "Content-Type: " + mimeType + "\r\n";
    headers += "Content-Length: " + QByteArray::number(transfer->remaining) + "\r\n";
    headers += "Accept-Ranges: bytes\r\nConnection: close\r\n";
    if (partial) {
        headers += "Content-Range: bytes " + QByteArray::number(start) + "-" +
                   QByteArray::number(end) + "/" + QByteArray::number(fileSize) + "\r\n";
    }
    headers += "\r\n";
    socket->write(headers);
    m_transfers.insert(socket, transfer);
    pumpTransfer(socket);
}

void DlnaCastController::pumpTransfer(QTcpSocket* socket) {
    const auto it = m_transfers.find(socket);
    if (it == m_transfers.end() || socket->bytesToWrite() > kMaxQueuedBytes) {
        return;
    }
    const QSharedPointer<Transfer> transfer = it.value();
    while (socket->bytesToWrite() <= kMaxQueuedBytes) {
        if (transfer->pendingOffset < transfer->pending.size()) {
            const qint64 written =
                socket->write(transfer->pending.constData() + transfer->pendingOffset,
                              transfer->pending.size() - transfer->pendingOffset);
            if (written < 0) {
                socket->abort();
                return;
            }
            if (written == 0) {
                return;
            }
            transfer->pendingOffset += written;
            if (transfer->pendingOffset < transfer->pending.size()) {
                return;
            }
            transfer->pending.clear();
            transfer->pendingOffset = 0;
            continue;
        }
        if (transfer->remaining <= 0) {
            socket->disconnectFromHost();
            return;
        }
        const qint64 chunkSize = qMin(kTransferChunkSize, transfer->remaining);
        transfer->pending = transfer->file.read(chunkSize);
        if (transfer->pending.isEmpty()) {
            socket->abort();
            return;
        }
        transfer->remaining -= transfer->pending.size();
    }
}

} // namespace memi::ui
