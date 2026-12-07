#include "platform/MediaSessionBridge.h"

#ifdef MEMIPLAYER_HAS_DBUS
#include "platform/MediaSessionMpris_p.h"
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#endif

#ifdef _WIN32
#include <QAbstractNativeEventFilter>
#include <QCoreApplication>
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include <QWidget>

#include <algorithm>
#include <cmath>

namespace memi::platform {

#ifdef __APPLE__
void* createMacMediaSession(MediaSessionBridge* bridge);
void updateMacMediaSession(void* handle, const MediaSessionState& state);
void destroyMacMediaSession(void* handle);
#endif

#ifdef MEMIPLAYER_HAS_DBUS

MprisRootAdaptor::MprisRootAdaptor(MediaSessionBridge* bridge)
    : QDBusAbstractAdaptor(bridge), m_bridge(bridge) {}

QStringList MprisRootAdaptor::supportedUriSchemes() const {
    return {
        QStringLiteral("file"), QStringLiteral("http"), QStringLiteral("https"),
        QStringLiteral("rtsp"), QStringLiteral("rtmp"), QStringLiteral("dvd"),
        QStringLiteral("bd"),   QStringLiteral("cdda"),
    };
}

QStringList MprisRootAdaptor::supportedMimeTypes() const {
    return {
        QStringLiteral("video/mp4"),  QStringLiteral("video/x-matroska"),
        QStringLiteral("video/webm"), QStringLiteral("video/x-msvideo"),
        QStringLiteral("audio/mpeg"), QStringLiteral("audio/flac"),
        QStringLiteral("audio/ogg"),  QStringLiteral("audio/opus"),
        QStringLiteral("audio/wav"),  QStringLiteral("audio/aac"),
    };
}

void MprisRootAdaptor::Raise() {
    emit m_bridge->raiseRequested();
}

void MprisRootAdaptor::Quit() {
    emit m_bridge->quitRequested();
}

MprisPlayerAdaptor::MprisPlayerAdaptor(MediaSessionBridge* bridge)
    : QDBusAbstractAdaptor(bridge), m_bridge(bridge) {}

QString MprisPlayerAdaptor::playbackStatus() const {
    return MediaSessionBridge::mprisPlaybackStatus(m_bridge->currentState().playbackState);
}

QString MprisPlayerAdaptor::loopStatus() const {
    return MediaSessionBridge::mprisLoopStatus(m_bridge->currentState().repeatMode);
}

void MprisPlayerAdaptor::setLoopStatus(const QString& status) {
    emit m_bridge->loopModeRequested(MediaSessionBridge::repeatModeFromMpris(status));
}

void MprisPlayerAdaptor::setRate(double rate) {
    emit m_bridge->rateRequested(std::clamp(rate, 0.25, 4.0));
}

void MprisPlayerAdaptor::setShuffle(bool enabled) {
    emit m_bridge->shuffleRequested(enabled);
}

QVariantMap MprisPlayerAdaptor::metadata() const {
    return MediaSessionBridge::buildMprisMetadata(m_bridge->currentState());
}

void MprisPlayerAdaptor::setVolume(double volume) {
    emit m_bridge->volumeChangeRequested(std::clamp(volume, 0.0, 1.5));
}

qlonglong MprisPlayerAdaptor::position() const {
    return static_cast<qlonglong>((std::max)(0.0, m_bridge->currentState().positionSeconds) *
                                  1000000.0);
}

void MprisPlayerAdaptor::Next() {
    emit m_bridge->nextRequested();
}

void MprisPlayerAdaptor::Previous() {
    emit m_bridge->previousRequested();
}

void MprisPlayerAdaptor::Pause() {
    emit m_bridge->pauseRequested();
}

void MprisPlayerAdaptor::PlayPause() {
    emit m_bridge->playPauseRequested();
}

void MprisPlayerAdaptor::Stop() {
    emit m_bridge->stopRequested();
}

void MprisPlayerAdaptor::Play() {
    emit m_bridge->playRequested();
}

void MprisPlayerAdaptor::Seek(qlonglong offsetMicros) {
    emit m_bridge->seekRelativeRequested(static_cast<double>(offsetMicros) / 1000000.0);
}

void MprisPlayerAdaptor::SetPosition(const QDBusObjectPath& trackId, qlonglong positionMicros) {
    Q_UNUSED(trackId);
    if (positionMicros >= 0) {
        emit m_bridge->seekAbsoluteRequested(static_cast<double>(positionMicros) / 1000000.0);
    }
}

void MprisPlayerAdaptor::OpenUri(const QString& uri) {
    Q_UNUSED(uri);
}

#endif // MEMIPLAYER_HAS_DBUS

#ifdef _WIN32

class WindowsMediaKeyFilter final : public QAbstractNativeEventFilter {
  public:
    explicit WindowsMediaKeyFilter(MediaSessionBridge* bridge) : m_bridge(bridge) {}

    bool nativeEventFilter(const QByteArray& eventType, void* message, qintptr* result) override {
        if (eventType != "windows_generic_MSG" || !message || !m_bridge) {
            return false;
        }
        MSG* msg = static_cast<MSG*>(message);
        if (msg->message != WM_APPCOMMAND) {
            return false;
        }
        const short cmd = GET_APPCOMMAND_LPARAM(msg->lParam);
        switch (cmd) {
        case APPCOMMAND_MEDIA_PLAY_PAUSE:
            emit m_bridge->playPauseRequested();
            if (result) {
                *result = TRUE;
            }
            return true;
        case APPCOMMAND_MEDIA_PLAY:
            emit m_bridge->playRequested();
            if (result) {
                *result = TRUE;
            }
            return true;
        case APPCOMMAND_MEDIA_PAUSE:
            emit m_bridge->pauseRequested();
            if (result) {
                *result = TRUE;
            }
            return true;
        case APPCOMMAND_MEDIA_STOP:
            emit m_bridge->stopRequested();
            if (result) {
                *result = TRUE;
            }
            return true;
        case APPCOMMAND_MEDIA_NEXTTRACK:
            emit m_bridge->nextRequested();
            if (result) {
                *result = TRUE;
            }
            return true;
        case APPCOMMAND_MEDIA_PREVIOUSTRACK:
            emit m_bridge->previousRequested();
            if (result) {
                *result = TRUE;
            }
            return true;
        default:
            return false;
        }
    }

  private:
    MediaSessionBridge* m_bridge = nullptr;
};

#endif // _WIN32

class MediaSessionBridge::Backend {
  public:
#ifdef MEMIPLAYER_HAS_DBUS
    MprisRootAdaptor* rootAdaptor = nullptr;
    MprisPlayerAdaptor* playerAdaptor = nullptr;
    QString serviceName;
#endif
#ifdef _WIN32
    WindowsMediaKeyFilter* winFilter = nullptr;
#endif
#ifdef __APPLE__
    void* macHandle = nullptr;
#endif
};

MediaSessionBridge::MediaSessionBridge(QObject* parent)
    : QObject(parent), m_backend(new Backend()) {}

MediaSessionBridge::~MediaSessionBridge() {
#ifdef MEMIPLAYER_HAS_DBUS
    if (m_active && !m_backend->serviceName.isEmpty()) {
        QDBusConnection bus = QDBusConnection::sessionBus();
        bus.unregisterObject(QStringLiteral("/org/mpris/MediaPlayer2"));
        bus.unregisterService(m_backend->serviceName);
    }
#endif
#ifdef _WIN32
    if (m_backend->winFilter && qApp) {
        qApp->removeNativeEventFilter(m_backend->winFilter);
        delete m_backend->winFilter;
        m_backend->winFilter = nullptr;
    }
#endif
#ifdef __APPLE__
    if (m_backend->macHandle) {
        destroyMacMediaSession(m_backend->macHandle);
        m_backend->macHandle = nullptr;
    }
#endif
    delete m_backend;
    m_backend = nullptr;
}

void MediaSessionBridge::start(QWidget* windowForWinId) {
    Q_UNUSED(windowForWinId);
    if (m_active) {
        return;
    }

#ifdef MEMIPLAYER_HAS_DBUS
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (bus.isConnected()) {
        m_backend->rootAdaptor = new MprisRootAdaptor(this);
        m_backend->playerAdaptor = new MprisPlayerAdaptor(this);

        if (bus.registerObject(QStringLiteral("/org/mpris/MediaPlayer2"), this)) {
            QString baseName = QStringLiteral("org.mpris.MediaPlayer2.memiplayer");
            if (!bus.registerService(baseName)) {
                baseName = QStringLiteral("org.mpris.MediaPlayer2.memiplayer.instance%1")
                               .arg(QCoreApplication::applicationPid());
                if (bus.registerService(baseName)) {
                    m_backend->serviceName = baseName;
                    m_active = true;
                }
            } else {
                m_backend->serviceName = baseName;
                m_active = true;
            }
        }
    }
#endif

#ifdef _WIN32
    if (qApp) {
        m_backend->winFilter = new WindowsMediaKeyFilter(this);
        qApp->installNativeEventFilter(m_backend->winFilter);
        m_active = true;
    }
#endif

#ifdef __APPLE__
    m_backend->macHandle = createMacMediaSession(this);
    m_active = (m_backend->macHandle != nullptr);
#endif
}

void MediaSessionBridge::updateState(const MediaSessionState& state) {
    const MediaSessionState prev = m_state;
    m_state = state;

#ifdef MEMIPLAYER_HAS_DBUS
    if (m_active && m_backend->playerAdaptor) {
        QVariantMap changed;
        if (prev.playbackState != state.playbackState) {
            changed.insert(QStringLiteral("PlaybackStatus"),
                           mprisPlaybackStatus(state.playbackState));
        }
        if (prev.repeatMode != state.repeatMode) {
            changed.insert(QStringLiteral("LoopStatus"), mprisLoopStatus(state.repeatMode));
        }
        if (prev.shuffle != state.shuffle) {
            changed.insert(QStringLiteral("Shuffle"), state.shuffle);
        }
        if (std::abs(prev.rate - state.rate) > 0.001) {
            changed.insert(QStringLiteral("Rate"), state.rate);
        }
        if (std::abs(prev.volume - state.volume) > 0.001) {
            changed.insert(QStringLiteral("Volume"), state.volume);
        }
        if (prev.title != state.title || prev.artist != state.artist || prev.album != state.album ||
            std::abs(prev.durationSeconds - state.durationSeconds) > 0.5) {
            changed.insert(QStringLiteral("Metadata"), buildMprisMetadata(state));
        }
        if (prev.canPlay != state.canPlay) {
            changed.insert(QStringLiteral("CanPlay"), state.canPlay);
        }
        if (prev.canPause != state.canPause) {
            changed.insert(QStringLiteral("CanPause"), state.canPause);
        }
        if (prev.canGoNext != state.canGoNext) {
            changed.insert(QStringLiteral("CanGoNext"), state.canGoNext);
        }
        if (prev.canGoPrevious != state.canGoPrevious) {
            changed.insert(QStringLiteral("CanGoPrevious"), state.canGoPrevious);
        }
        if (prev.canSeek != state.canSeek) {
            changed.insert(QStringLiteral("CanSeek"), state.canSeek);
        }

        if (!changed.isEmpty()) {
            QDBusMessage sig =
                QDBusMessage::createSignal(QStringLiteral("/org/mpris/MediaPlayer2"),
                                           QStringLiteral("org.freedesktop.DBus.Properties"),
                                           QStringLiteral("PropertiesChanged"));
            sig << QStringLiteral("org.mpris.MediaPlayer2.Player") << changed << QStringList{};
            QDBusConnection::sessionBus().send(sig);
        }
    }
#else
    Q_UNUSED(prev);
#endif

#ifdef __APPLE__
    if (m_active && m_backend->macHandle) {
        updateMacMediaSession(m_backend->macHandle, state);
    }
#endif
}

void MediaSessionBridge::notifySeeked(double positionSeconds) {
    m_state.positionSeconds = (std::max)(0.0, positionSeconds);
#ifdef MEMIPLAYER_HAS_DBUS
    if (m_active && m_backend->playerAdaptor) {
        emit m_backend->playerAdaptor->Seeked(
            static_cast<qlonglong>(m_state.positionSeconds * 1000000.0));
    }
#endif
}

QString MediaSessionBridge::mprisPlaybackStatus(engine::PlaybackState state) {
    switch (state) {
    case engine::PlaybackState::Playing:
    case engine::PlaybackState::Loading:
        return QStringLiteral("Playing");
    case engine::PlaybackState::Paused:
        return QStringLiteral("Paused");
    case engine::PlaybackState::Stopped:
        return QStringLiteral("Stopped");
    }
    return QStringLiteral("Stopped");
}

QString MediaSessionBridge::mprisLoopStatus(playlist::RepeatMode mode) {
    switch (mode) {
    case playlist::RepeatMode::Off:
        return QStringLiteral("None");
    case playlist::RepeatMode::All:
        return QStringLiteral("Playlist");
    case playlist::RepeatMode::One:
        return QStringLiteral("Track");
    }
    return QStringLiteral("None");
}

playlist::RepeatMode MediaSessionBridge::repeatModeFromMpris(const QString& loopStatus) {
    if (loopStatus == QStringLiteral("Track")) {
        return playlist::RepeatMode::One;
    }
    if (loopStatus == QStringLiteral("Playlist")) {
        return playlist::RepeatMode::All;
    }
    return playlist::RepeatMode::Off;
}

QVariantMap MediaSessionBridge::buildMprisMetadata(const MediaSessionState& state) {
    QVariantMap map;
#ifdef MEMIPLAYER_HAS_DBUS
    map.insert(QStringLiteral("mpris:trackid"),
               QVariant::fromValue(QDBusObjectPath(QStringLiteral("/org/memiplayer/track/1"))));
#else
    map.insert(QStringLiteral("mpris:trackid"), QStringLiteral("/org/memiplayer/track/1"));
#endif
    if (!state.title.isEmpty()) {
        map.insert(QStringLiteral("xesam:title"), state.title);
    }
    if (!state.artist.isEmpty()) {
        map.insert(QStringLiteral("xesam:artist"), QStringList{state.artist});
    }
    if (!state.album.isEmpty()) {
        map.insert(QStringLiteral("xesam:album"), state.album);
    }
    if (state.durationSeconds > 0.0) {
        map.insert(QStringLiteral("mpris:length"),
                   static_cast<qlonglong>(state.durationSeconds * 1000000.0));
    }
    return map;
}

} // namespace memi::platform
