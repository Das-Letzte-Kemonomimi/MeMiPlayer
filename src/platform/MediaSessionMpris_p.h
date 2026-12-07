#pragma once

#ifdef MEMIPLAYER_HAS_DBUS

#include "platform/MediaSessionBridge.h"

#include <QDBusAbstractAdaptor>
#include <QDBusObjectPath>
#include <QStringList>
#include <QVariantMap>

namespace memi::platform {

class MprisRootAdaptor final : public QDBusAbstractAdaptor {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.mpris.MediaPlayer2")
    Q_PROPERTY(bool CanQuit READ canQuit)
    Q_PROPERTY(bool CanRaise READ canRaise)
    Q_PROPERTY(bool HasTrackList READ hasTrackList)
    Q_PROPERTY(QString Identity READ identity)
    Q_PROPERTY(QString DesktopEntry READ desktopEntry)
    Q_PROPERTY(QStringList SupportedUriSchemes READ supportedUriSchemes)
    Q_PROPERTY(QStringList SupportedMimeTypes READ supportedMimeTypes)

  public:
    explicit MprisRootAdaptor(MediaSessionBridge* bridge);

    bool canQuit() const { return true; }
    bool canRaise() const { return true; }
    bool hasTrackList() const { return false; }
    QString identity() const { return QStringLiteral("MeMiPlayer"); }
    QString desktopEntry() const { return QStringLiteral("memiplayer"); }
    QStringList supportedUriSchemes() const;
    QStringList supportedMimeTypes() const;

  public slots:
    void Raise();
    void Quit();

  private:
    MediaSessionBridge* m_bridge = nullptr;
};

class MprisPlayerAdaptor final : public QDBusAbstractAdaptor {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.mpris.MediaPlayer2.Player")
    Q_PROPERTY(QString PlaybackStatus READ playbackStatus)
    Q_PROPERTY(QString LoopStatus READ loopStatus WRITE setLoopStatus)
    Q_PROPERTY(double Rate READ rate WRITE setRate)
    Q_PROPERTY(bool Shuffle READ shuffle WRITE setShuffle)
    Q_PROPERTY(QVariantMap Metadata READ metadata)
    Q_PROPERTY(double Volume READ volume WRITE setVolume)
    Q_PROPERTY(qlonglong Position READ position)
    Q_PROPERTY(double MinimumRate READ minimumRate)
    Q_PROPERTY(double MaximumRate READ maximumRate)
    Q_PROPERTY(bool CanGoNext READ canGoNext)
    Q_PROPERTY(bool CanGoPrevious READ canGoPrevious)
    Q_PROPERTY(bool CanPlay READ canPlay)
    Q_PROPERTY(bool CanPause READ canPause)
    Q_PROPERTY(bool CanSeek READ canSeek)
    Q_PROPERTY(bool CanControl READ canControl)

  public:
    explicit MprisPlayerAdaptor(MediaSessionBridge* bridge);

    QString playbackStatus() const;
    QString loopStatus() const;
    void setLoopStatus(const QString& status);
    double rate() const { return m_bridge->currentState().rate; }
    void setRate(double rate);
    bool shuffle() const { return m_bridge->currentState().shuffle; }
    void setShuffle(bool enabled);
    QVariantMap metadata() const;
    double volume() const { return m_bridge->currentState().volume; }
    void setVolume(double volume);
    qlonglong position() const;
    double minimumRate() const { return 0.25; }
    double maximumRate() const { return 4.0; }
    bool canGoNext() const { return m_bridge->currentState().canGoNext; }
    bool canGoPrevious() const { return m_bridge->currentState().canGoPrevious; }
    bool canPlay() const { return m_bridge->currentState().canPlay; }
    bool canPause() const { return m_bridge->currentState().canPause; }
    bool canSeek() const { return m_bridge->currentState().canSeek; }
    bool canControl() const { return true; }

  public slots:
    void Next();
    void Previous();
    void Pause();
    void PlayPause();
    void Stop();
    void Play();
    void Seek(qlonglong offsetMicros);
    void SetPosition(const QDBusObjectPath& trackId, qlonglong positionMicros);
    void OpenUri(const QString& uri);

  signals:
    void Seeked(qlonglong positionMicros);

  private:
    MediaSessionBridge* m_bridge = nullptr;
};

} // namespace memi::platform

#endif // MEMIPLAYER_HAS_DBUS
