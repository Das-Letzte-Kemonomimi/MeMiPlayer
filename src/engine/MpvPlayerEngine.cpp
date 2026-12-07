#include "engine/MpvPlayerEngine.h"

#include <QDir>
#include <QFileInfo>
#include <QMetaObject>
#include <QStandardPaths>
#include <QStringList>
#include <QUrl>

#include <algorithm>
#include <cmath>

namespace memi::engine {

namespace {
constexpr std::array<int, 10> kEqFrequenciesHz{31,   62,   125,  250,  500,
                                               1000, 2000, 4000, 8000, 16000};
} // namespace

MpvPlayerEngine::MpvPlayerEngine(QObject* parent) : IPlayerEngine(parent) {
    m_mpv = mpv_create();
    if (!m_mpv) {
        return;
    }

    // libmpv embedded rendering setup
    mpv_set_option_string(m_mpv, "vo", "libmpv");
    mpv_set_option_string(m_mpv, "terminal", "no");
    mpv_set_option_string(m_mpv, "msg-level", "all=warn");
    mpv_set_option_string(m_mpv, "keep-open", "no");
    mpv_set_option_string(m_mpv, "idle", "yes");

    // Preserve pitch on 0.25x - 4.0x speed changes & cleanly downmix surround audio
    mpv_set_option_string(m_mpv, "audio-pitch-correction", "yes");
    mpv_set_option_string(m_mpv, "ad-lavc-downmix", "yes");
    mpv_set_option_string(m_mpv, "vd-lavc-threads", "0");
    mpv_set_option_string(m_mpv, "af", "");

    // Enable yt-dlp hook for streaming URLs (YouTube, Twitch, etc.)
    mpv_set_option_string(m_mpv, "ytdl", "yes");
    mpv_set_option_string(m_mpv, "ytdl-format", "bestvideo[height<=?1080]+bestaudio/best");

    // Hardware acceleration auto-safe selects DXVA2/D3D11VA on Windows,
    // VAAPI/VDPAU on Linux, VideoToolbox on macOS, falling back safely to SW decode.
    mpv_set_option_string(m_mpv, "hwdec", "auto-safe");

    // Universal container, external track, disc & animated image support
    mpv_set_option_string(m_mpv, "hr-seek", "yes");
    mpv_set_option_string(m_mpv, "demuxer-max-bytes", "64MiB");
    mpv_set_option_string(m_mpv, "demuxer-max-back-bytes", "32MiB");
    mpv_set_option_string(m_mpv, "cache", "yes");
    mpv_set_option_string(m_mpv, "sub-auto", "all");
    mpv_set_option_string(m_mpv, "audio-file-auto", "fuzzy");
    mpv_set_option_string(m_mpv, "cover-art-auto", "fuzzy");
    mpv_set_option_string(m_mpv, "load-unsafe-playlists", "yes");
    mpv_set_option_string(m_mpv, "image-display-duration", "5");

    if (mpv_initialize(m_mpv) < 0) {
        mpv_destroy(m_mpv);
        m_mpv = nullptr;
        return;
    }

    mpv_observe_property(m_mpv, 0, "time-pos", MPV_FORMAT_DOUBLE);
    mpv_observe_property(m_mpv, 0, "duration", MPV_FORMAT_DOUBLE);
    mpv_observe_property(m_mpv, 0, "pause", MPV_FORMAT_FLAG);
    mpv_observe_property(m_mpv, 0, "volume", MPV_FORMAT_DOUBLE);
    mpv_observe_property(m_mpv, 0, "mute", MPV_FORMAT_FLAG);
    mpv_observe_property(m_mpv, 0, "speed", MPV_FORMAT_DOUBLE);
    mpv_observe_property(m_mpv, 0, "track-list/count", MPV_FORMAT_INT64);
    mpv_observe_property(m_mpv, 0, "chapter-list/count", MPV_FORMAT_INT64);
    mpv_observe_property(m_mpv, 0, "hwdec-current", MPV_FORMAT_STRING);
    mpv_observe_property(m_mpv, 0, "media-title", MPV_FORMAT_STRING);
    mpv_observe_property(m_mpv, 0, "video-params/w", MPV_FORMAT_INT64);
    mpv_observe_property(m_mpv, 0, "video-params/h", MPV_FORMAT_INT64);
    mpv_observe_property(m_mpv, 0, "eof-reached", MPV_FORMAT_FLAG);
    mpv_observe_property(m_mpv, 0, "core-idle", MPV_FORMAT_FLAG);

    mpv_set_wakeup_callback(m_mpv, &MpvPlayerEngine::onMpvWakeup, this);
}

MpvPlayerEngine::~MpvPlayerEngine() {
    destroyRenderContext();
    if (m_mpv) {
        mpv_set_wakeup_callback(m_mpv, nullptr, nullptr);
        mpv_terminate_destroy(m_mpv);
        m_mpv = nullptr;
    }
}

bool MpvPlayerEngine::initRenderContext(void* (*getProcAddress)(void*, const char*),
                                        void* procAddressCtx) {
    QMutexLocker locker(&m_renderMutex);
    if (!m_mpv || m_renderCtx) {
        return m_renderCtx != nullptr;
    }

    mpv_opengl_init_params glInitParams{getProcAddress, procAddressCtx};
    int advancedControl = 1;
    mpv_render_param params[] = {
        {MPV_RENDER_PARAM_API_TYPE, const_cast<char*>(MPV_RENDER_API_TYPE_OPENGL)},
        {MPV_RENDER_PARAM_OPENGL_INIT_PARAMS, &glInitParams},
        {MPV_RENDER_PARAM_ADVANCED_CONTROL, &advancedControl},
        {MPV_RENDER_PARAM_INVALID, nullptr},
    };

    if (mpv_render_context_create(&m_renderCtx, m_mpv, params) < 0) {
        m_renderCtx = nullptr;
        return false;
    }

    mpv_render_context_set_update_callback(m_renderCtx, &MpvPlayerEngine::onRenderUpdate, this);
    return true;
}

void MpvPlayerEngine::renderFrame(int fbo, int width, int height, bool flipY) {
    QMutexLocker locker(&m_renderMutex);
    if (!m_renderCtx || width <= 0 || height <= 0) {
        return;
    }

    mpv_opengl_fbo mpfbo{fbo, width, height, 0};
    int flip = flipY ? 1 : 0;
    mpv_render_param params[] = {
        {MPV_RENDER_PARAM_OPENGL_FBO, &mpfbo},
        {MPV_RENDER_PARAM_FLIP_Y, &flip},
        {MPV_RENDER_PARAM_INVALID, nullptr},
    };
    mpv_render_context_render(m_renderCtx, params);
}

void MpvPlayerEngine::reportSwap() {
    QMutexLocker locker(&m_renderMutex);
    if (m_renderCtx) {
        mpv_render_context_report_swap(m_renderCtx);
    }
}

void MpvPlayerEngine::destroyRenderContext() {
    QMutexLocker locker(&m_renderMutex);
    if (m_renderCtx) {
        mpv_render_context_set_update_callback(m_renderCtx, nullptr, nullptr);
        mpv_render_context_free(m_renderCtx);
        m_renderCtx = nullptr;
    }
}

void MpvPlayerEngine::onMpvWakeup(void* ctx) {
    auto* self = static_cast<MpvPlayerEngine*>(ctx);
    QMetaObject::invokeMethod(self, &MpvPlayerEngine::processMpvEvents, Qt::QueuedConnection);
}

void MpvPlayerEngine::onRenderUpdate(void* ctx) {
    auto* self = static_cast<MpvPlayerEngine*>(ctx);
    QMetaObject::invokeMethod(self, &MpvPlayerEngine::frameReadyToDraw, Qt::QueuedConnection);
}

void MpvPlayerEngine::load(const QString& source, double startSeconds) {
    if (!m_mpv || source.trimmed().isEmpty()) {
        return;
    }

    m_currentSource = source;
    m_pendingStartSeconds = std::max(0.0, startSeconds);
    m_position = m_pendingStartSeconds;
    m_duration = 0.0;
    m_eofReached = false;
    m_metadata = MediaMetadata{};
    m_tracks.clear();
    m_chapters.clear();
    emit metadataChanged(m_metadata);
    emit tracksChanged(m_tracks);
    emit chaptersChanged(m_chapters);

    setState(PlaybackState::Loading);

    QString targetSource = source;
    const QFileInfo fi(source);
    if (fi.exists() && fi.isDir()) {
        const QDir dir(source);
        if (dir.exists(QStringLiteral("BDMV"))) {
            setPropertyString("bluray-device", source);
            targetSource = QStringLiteral("bd://");
        } else if (dir.exists(QStringLiteral("VIDEO_TS")) ||
                   dir.dirName().compare(QStringLiteral("VIDEO_TS"), Qt::CaseInsensitive) == 0) {
            setPropertyString("dvd-device", source);
            targetSource = QStringLiteral("dvd://");
        }
    }

    const QByteArray srcUtf8 = targetSource.toUtf8();
    if (m_pendingStartSeconds > 0.5) {
        setPropertyDouble("start", m_pendingStartSeconds);
    } else {
        setPropertyString("start", QStringLiteral("none"));
    }

    const char* cmd[] = {"loadfile", srcUtf8.constData(), "replace", nullptr};
    mpv_command_async(m_mpv, 0, cmd);
    setPropertyFlag("pause", false);
}

QList<CodecEntry> MpvPlayerEngine::supportedDecoders() const {
    QList<CodecEntry> out;
    if (!m_mpv) {
        return out;
    }
    mpv_node node{};
    if (mpv_get_property(m_mpv, "decoder-list", MPV_FORMAT_NODE, &node) < 0) {
        return out;
    }
    if (node.format == MPV_FORMAT_NODE_ARRAY && node.u.list) {
        for (int i = 0; i < node.u.list->num; ++i) {
            const mpv_node& item = node.u.list->values[i];
            if (item.format != MPV_FORMAT_NODE_MAP || !item.u.list) {
                continue;
            }
            CodecEntry entry;
            for (int k = 0; k < item.u.list->num; ++k) {
                const QByteArray key(item.u.list->keys[k]);
                const mpv_node& val = item.u.list->values[k];
                if (val.format != MPV_FORMAT_STRING || !val.u.string) {
                    continue;
                }
                if (key == "codec") {
                    entry.codec = QString::fromUtf8(val.u.string);
                } else if (key == "description") {
                    entry.description = QString::fromUtf8(val.u.string);
                }
            }
            if (!entry.codec.isEmpty()) {
                out.push_back(entry);
            }
        }
    }
    mpv_free_node_contents(&node);
    return out;
}

QList<QString> MpvPlayerEngine::supportedDemuxers() const {
    QList<QString> out;
    if (!m_mpv) {
        return out;
    }
    mpv_node node{};
    if (mpv_get_property(m_mpv, "demuxer-lavf-list", MPV_FORMAT_NODE, &node) < 0) {
        return out;
    }
    if (node.format == MPV_FORMAT_NODE_ARRAY && node.u.list) {
        for (int i = 0; i < node.u.list->num; ++i) {
            const mpv_node& item = node.u.list->values[i];
            if (item.format == MPV_FORMAT_STRING && item.u.string) {
                out.push_back(QString::fromUtf8(item.u.string));
            }
        }
    }
    mpv_free_node_contents(&node);
    return out;
}

void MpvPlayerEngine::play() {
    if (!m_mpv) {
        return;
    }
    if (m_state == PlaybackState::Stopped && !m_currentSource.isEmpty()) {
        load(m_currentSource, 0.0);
        return;
    }
    setPropertyFlag("pause", false);
}

void MpvPlayerEngine::pause() {
    if (!m_mpv) {
        return;
    }
    setPropertyFlag("pause", true);
}

void MpvPlayerEngine::togglePlayPause() {
    if (m_state == PlaybackState::Playing) {
        pause();
    } else {
        play();
    }
}

void MpvPlayerEngine::stop() {
    if (!m_mpv) {
        return;
    }
    const char* cmd[] = {"stop", nullptr};
    mpv_command_async(m_mpv, 0, cmd);
    m_position = 0.0;
    m_duration = 0.0;
    emit positionChanged(0.0);
    emit durationChanged(0.0);
    setState(PlaybackState::Stopped);
}

void MpvPlayerEngine::seekAbsolute(double seconds) {
    if (!m_mpv || m_state == PlaybackState::Stopped) {
        return;
    }
    const double clamped = std::max(0.0, seconds);
    const QByteArray posStr = QByteArray::number(clamped, 'f', 3);
    const char* cmd[] = {"seek", posStr.constData(), "absolute", nullptr};
    mpv_command_async(m_mpv, 0, cmd);
}

void MpvPlayerEngine::seekRelative(double deltaSeconds) {
    if (!m_mpv || m_state == PlaybackState::Stopped) {
        return;
    }
    const QByteArray deltaStr = QByteArray::number(deltaSeconds, 'f', 3);
    const char* cmd[] = {"seek", deltaStr.constData(), "relative", nullptr};
    mpv_command_async(m_mpv, 0, cmd);
}

void MpvPlayerEngine::setVolume(int volumePercent) {
    const int clamped = std::clamp(volumePercent, 0, 150);
    m_volume = clamped;
    if (m_mpv) {
        setPropertyDouble("volume", static_cast<double>(clamped));
    }
    emit volumeChanged(m_volume);
}

void MpvPlayerEngine::setMuted(bool muted) {
    m_muted = muted;
    if (m_mpv) {
        setPropertyFlag("mute", muted);
    }
    emit mutedChanged(m_muted);
}

void MpvPlayerEngine::setSpeed(double rate) {
    const double clamped = std::clamp(rate, 0.25, 4.0);
    m_speed = clamped;
    if (m_mpv) {
        setPropertyDouble("speed", clamped);
    }
    emit speedChanged(m_speed);
}

void MpvPlayerEngine::setAudioTrack(int trackId) {
    if (!m_mpv) {
        return;
    }
    if (trackId <= 0) {
        setPropertyString("aid", QStringLiteral("no"));
    } else {
        setPropertyString("aid", QString::number(trackId));
    }
    refreshTracks();
}

void MpvPlayerEngine::setSubtitleTrack(int trackId) {
    if (!m_mpv) {
        return;
    }
    if (trackId <= 0) {
        setPropertyString("sid", QStringLiteral("no"));
    } else {
        setPropertyString("sid", QString::number(trackId));
    }
    refreshTracks();
}

void MpvPlayerEngine::addExternalSubtitle(const QString& filePath) {
    if (!m_mpv || filePath.isEmpty()) {
        return;
    }
    const QByteArray utf8 = filePath.toUtf8();
    const char* cmd[] = {"sub-add", utf8.constData(), "select", nullptr};
    mpv_command_async(m_mpv, 0, cmd);
}

void MpvPlayerEngine::setChapter(int chapterIndex) {
    if (!m_mpv || chapterIndex < 0) {
        return;
    }
    int64_t idx = chapterIndex;
    mpv_set_property_async(m_mpv, 0, "chapter", MPV_FORMAT_INT64, &idx);
}

void MpvPlayerEngine::setAudioDelay(double seconds) {
    if (!m_mpv) {
        return;
    }
    setPropertyDouble("audio-delay", std::clamp(seconds, -10.0, 10.0));
}

void MpvPlayerEngine::applyVideoFilters(const VideoFilterSettings& filters) {
    if (!m_mpv) {
        return;
    }
    setPropertyDouble("brightness", std::clamp(filters.brightness, -100, 100));
    setPropertyDouble("contrast", std::clamp(filters.contrast, -100, 100));
    setPropertyDouble("saturation", std::clamp(filters.saturation, -100, 100));
    setPropertyFlag("deinterlace", filters.deinterlace);

    if (filters.aspectRatio == QStringLiteral("auto") || filters.aspectRatio.isEmpty()) {
        setPropertyString("video-aspect-override", QStringLiteral("-1"));
    } else {
        setPropertyString("video-aspect-override", filters.aspectRatio);
    }
}

QString MpvPlayerEngine::buildEqualizerFilterString(const AudioEqualizerSettings& eq) {
    QStringList chain;
    if (eq.enabled) {
        for (size_t i = 0; i < kEqFrequenciesHz.size(); ++i) {
            const double gain = std::clamp(eq.bandGainsDb[i], -12.0, 12.0);
            if (std::abs(gain) > 0.05) {
                chain << QStringLiteral("lavfi=[equalizer=f=%1:t=q:w=1.4:g=%2]")
                             .arg(kEqFrequenciesHz[i])
                             .arg(gain, 0, 'f', 2);
            }
        }
    }
    if (eq.normalize) {
        chain << QStringLiteral("lavfi=[dynaudnorm=f=150:g=15]");
    }
    return chain.join(QLatin1Char(','));
}

void MpvPlayerEngine::applyAudioEqualizer(const AudioEqualizerSettings& eq) {
    if (!m_mpv) {
        return;
    }
    const QString filter = buildEqualizerFilterString(eq);
    setPropertyString("af", filter);
}

void MpvPlayerEngine::applySubtitleSettings(const SubtitleSettings& subs) {
    if (!m_mpv) {
        return;
    }
    setPropertyDouble("sub-font-size", std::clamp(subs.fontSize, 14, 120));
    setPropertyString("sub-color", subs.color.isEmpty() ? QStringLiteral("#FFFFFF") : subs.color);
    if (!subs.fontFamily.isEmpty()) {
        setPropertyString("sub-font", subs.fontFamily);
    }
    setPropertyDouble("sub-delay", std::clamp(subs.delaySeconds, -30.0, 30.0));
    setPropertyFlag("sub-visibility", subs.visible);
}

QString MpvPlayerEngine::hwAccelToMpvString(HwAccelMode mode) {
    switch (mode) {
    case HwAccelMode::Disabled:
        return QStringLiteral("no");
    case HwAccelMode::Vaapi:
        return QStringLiteral("vaapi");
    case HwAccelMode::Vdpau:
        return QStringLiteral("vdpau");
    case HwAccelMode::D3d11va:
        return QStringLiteral("d3d11va");
    case HwAccelMode::Dxva2:
        return QStringLiteral("dxva2");
    case HwAccelMode::VideoToolbox:
        return QStringLiteral("videotoolbox");
    case HwAccelMode::Nvdec:
        return QStringLiteral("nvdec");
    case HwAccelMode::Auto:
    default:
        return QStringLiteral("auto-safe");
    }
}

void MpvPlayerEngine::setHwAccelMode(HwAccelMode mode) {
    if (!m_mpv) {
        return;
    }
    setPropertyString("hwdec", hwAccelToMpvString(mode));
}

void MpvPlayerEngine::setYtDlpMaxHeight(int maxHeight) {
    if (!m_mpv) {
        return;
    }
    if (maxHeight <= 0) {
        setOptionString("ytdl-format", QStringLiteral("bestvideo+bestaudio/best"));
    } else if (maxHeight == 1) {
        // Audio-only mode
        setOptionString("ytdl-format", QStringLiteral("bestaudio/best"));
    } else {
        setOptionString(
            "ytdl-format",
            QStringLiteral("bestvideo[height<=?%1]+bestaudio/best[height<=?%1]").arg(maxHeight));
    }
}

void MpvPlayerEngine::captureScreenshot(const QString& filePath) {
    if (!m_mpv || filePath.isEmpty()) {
        return;
    }
    QDir().mkpath(QFileInfo(filePath).absolutePath());
    const QByteArray utf8 = filePath.toUtf8();
    const char* cmd[] = {"screenshot-to-file", utf8.constData(), "subtitles", nullptr};
    const int err = mpv_command(m_mpv, cmd);
    if (err >= 0) {
        emit screenshotSaved(filePath);
    } else {
        emit errorOccurred(
            QStringLiteral("Screenshot failed: %1").arg(QString::fromUtf8(mpv_error_string(err))));
    }
}

void MpvPlayerEngine::processMpvEvents() {
    while (m_mpv) {
        mpv_event* ev = mpv_wait_event(m_mpv, 0);
        if (!ev || ev->event_id == MPV_EVENT_NONE) {
            break;
        }

        switch (ev->event_id) {
        case MPV_EVENT_START_FILE:
            setState(PlaybackState::Loading);
            break;

        case MPV_EVENT_FILE_LOADED: {
            m_pausedForFile = false;
            setState(PlaybackState::Playing);
            refreshMetadata();
            refreshTracks();
            refreshChapters();
            emit mediaLoaded(m_currentSource);
            break;
        }

        case MPV_EVENT_END_FILE: {
            auto* end = static_cast<mpv_event_end_file*>(ev->data);
            const bool byError = (end && end->reason == MPV_END_FILE_REASON_ERROR);
            if (byError) {
                const QString errStr = end->error < 0
                                           ? QString::fromUtf8(mpv_error_string(end->error))
                                           : QStringLiteral("Unknown playback error");
                emit errorOccurred(errStr);
            }
            if (end && end->reason != MPV_END_FILE_REASON_STOP) {
                setState(PlaybackState::Stopped);
                emit endOfFileReached(byError);
            } else {
                setState(PlaybackState::Stopped);
            }
            break;
        }

        case MPV_EVENT_PROPERTY_CHANGE:
            handlePropertyChange(static_cast<mpv_event_property*>(ev->data));
            break;

        case MPV_EVENT_LOG_MESSAGE: {
            auto* msg = static_cast<mpv_event_log_message*>(ev->data);
            if (msg && msg->log_level <= MPV_LOG_LEVEL_ERROR) {
                const QString text = QString::fromUtf8(msg->text).trimmed();
                if (!text.isEmpty()) {
                    emit errorOccurred(text);
                }
            }
            break;
        }

        default:
            break;
        }
    }
}

void MpvPlayerEngine::handlePropertyChange(mpv_event_property* prop) {
    if (!prop || !prop->name) {
        return;
    }

    const QByteArray name(prop->name);
    if (name == "time-pos" && prop->format == MPV_FORMAT_DOUBLE && prop->data) {
        m_position = *static_cast<double*>(prop->data);
        emit positionChanged(m_position);
    } else if (name == "duration" && prop->format == MPV_FORMAT_DOUBLE && prop->data) {
        m_duration = *static_cast<double*>(prop->data);
        m_metadata.duration = m_duration;
        emit durationChanged(m_duration);
        emit metadataChanged(m_metadata);
    } else if (name == "pause" && prop->format == MPV_FORMAT_FLAG && prop->data) {
        m_pausedForFile = (*static_cast<int*>(prop->data) != 0);
        if (m_state != PlaybackState::Stopped && m_state != PlaybackState::Loading) {
            setState(m_pausedForFile ? PlaybackState::Paused : PlaybackState::Playing);
        }
    } else if (name == "volume" && prop->format == MPV_FORMAT_DOUBLE && prop->data) {
        const int vol = static_cast<int>(std::lround(*static_cast<double*>(prop->data)));
        if (vol != m_volume) {
            m_volume = vol;
            emit volumeChanged(m_volume);
        }
    } else if (name == "mute" && prop->format == MPV_FORMAT_FLAG && prop->data) {
        const bool m = (*static_cast<int*>(prop->data) != 0);
        if (m != m_muted) {
            m_muted = m;
            emit mutedChanged(m_muted);
        }
    } else if (name == "speed" && prop->format == MPV_FORMAT_DOUBLE && prop->data) {
        const double spd = *static_cast<double*>(prop->data);
        if (std::abs(spd - m_speed) > 0.001) {
            m_speed = spd;
            emit speedChanged(m_speed);
        }
    } else if (name == "track-list/count") {
        refreshTracks();
        refreshMetadata();
    } else if (name == "chapter-list/count") {
        refreshChapters();
    } else if (name == "hwdec-current" || name == "media-title" || name == "video-params/w" ||
               name == "video-params/h") {
        refreshMetadata();
    }
}

void MpvPlayerEngine::refreshTracks() {
    if (!m_mpv) {
        return;
    }
    m_tracks.clear();

    int64_t count = 0;
    if (mpv_get_property(m_mpv, "track-list/count", MPV_FORMAT_INT64, &count) < 0) {
        emit tracksChanged(m_tracks);
        return;
    }

    auto readStr = [this](const QString& key) -> QString {
        char* val = nullptr;
        if (mpv_get_property(m_mpv, key.toUtf8().constData(), MPV_FORMAT_STRING, &val) >= 0 &&
            val) {
            QString out = QString::fromUtf8(val);
            mpv_free(val);
            return out;
        }
        return {};
    };

    for (int64_t i = 0; i < count; ++i) {
        TrackInfo info;
        int64_t id = -1;
        int selected = 0;
        int external = 0;

        mpv_get_property(m_mpv, QStringLiteral("track-list/%1/id").arg(i).toUtf8().constData(),
                         MPV_FORMAT_INT64, &id);
        mpv_get_property(m_mpv,
                         QStringLiteral("track-list/%1/selected").arg(i).toUtf8().constData(),
                         MPV_FORMAT_FLAG, &selected);
        mpv_get_property(m_mpv,
                         QStringLiteral("track-list/%1/external").arg(i).toUtf8().constData(),
                         MPV_FORMAT_FLAG, &external);

        info.id = static_cast<int>(id);
        info.selected = (selected != 0);
        info.external = (external != 0);
        info.type = readStr(QStringLiteral("track-list/%1/type").arg(i));
        info.title = readStr(QStringLiteral("track-list/%1/title").arg(i));
        info.lang = readStr(QStringLiteral("track-list/%1/lang").arg(i));
        info.codec = readStr(QStringLiteral("track-list/%1/codec").arg(i));

        if (info.title.isEmpty()) {
            info.title = info.lang.isEmpty()
                             ? QStringLiteral("Track %1").arg(info.id)
                             : QStringLiteral("%1 (%2)").arg(info.lang.toUpper()).arg(info.id);
        }
        m_tracks.push_back(info);
    }

    emit tracksChanged(m_tracks);
}

void MpvPlayerEngine::refreshChapters() {
    if (!m_mpv) {
        return;
    }
    m_chapters.clear();

    int64_t count = 0;
    if (mpv_get_property(m_mpv, "chapter-list/count", MPV_FORMAT_INT64, &count) < 0) {
        emit chaptersChanged(m_chapters);
        return;
    }

    for (int64_t i = 0; i < count; ++i) {
        ChapterInfo ch;
        ch.index = static_cast<int>(i);
        char* titlePtr = nullptr;
        if (mpv_get_property(m_mpv,
                             QStringLiteral("chapter-list/%1/title").arg(i).toUtf8().constData(),
                             MPV_FORMAT_STRING, &titlePtr) >= 0 &&
            titlePtr) {
            ch.title = QString::fromUtf8(titlePtr);
            mpv_free(titlePtr);
        }
        if (ch.title.isEmpty()) {
            ch.title = QStringLiteral("Chapter %1").arg(i + 1);
        }
        double t = 0.0;
        if (mpv_get_property(m_mpv,
                             QStringLiteral("chapter-list/%1/time").arg(i).toUtf8().constData(),
                             MPV_FORMAT_DOUBLE, &t) >= 0) {
            ch.timeSeconds = t;
        }
        m_chapters.push_back(ch);
    }

    emit chaptersChanged(m_chapters);
}

void MpvPlayerEngine::refreshMetadata() {
    if (!m_mpv) {
        return;
    }

    auto readStr = [this](const char* prop) -> QString {
        char* val = nullptr;
        if (mpv_get_property(m_mpv, prop, MPV_FORMAT_STRING, &val) >= 0 && val) {
            QString out = QString::fromUtf8(val);
            mpv_free(val);
            return out;
        }
        return {};
    };

    m_metadata.title = readStr("media-title");
    m_metadata.artist = readStr("metadata/by-key/artist");
    m_metadata.album = readStr("metadata/by-key/album");
    m_metadata.videoCodec = readStr("video-format");
    m_metadata.audioCodec = readStr("audio-codec-name");
    m_metadata.hwDecCurrent = readStr("hwdec-current");

    int64_t w = 0, h = 0;
    mpv_get_property(m_mpv, "video-params/w", MPV_FORMAT_INT64, &w);
    mpv_get_property(m_mpv, "video-params/h", MPV_FORMAT_INT64, &h);
    m_metadata.width = static_cast<int>(w);
    m_metadata.height = static_cast<int>(h);

    double fps = 0.0;
    mpv_get_property(m_mpv, "container-fps", MPV_FORMAT_DOUBLE, &fps);
    m_metadata.fps = fps;

    m_metadata.hasVideo = (m_metadata.width > 0 && m_metadata.height > 0);
    m_metadata.hasAudio = !m_metadata.audioCodec.isEmpty();

    int seekable = 1;
    mpv_get_property(m_mpv, "seekable", MPV_FORMAT_FLAG, &seekable);
    m_metadata.isSeekable = (seekable != 0);

    emit metadataChanged(m_metadata);
}

void MpvPlayerEngine::setState(PlaybackState newState) {
    if (m_state != newState) {
        m_state = newState;
        emit stateChanged(m_state);
    }
}

void MpvPlayerEngine::setOptionString(const char* name, const QString& value) {
    if (m_mpv) {
        mpv_set_option_string(m_mpv, name, value.toUtf8().constData());
    }
}

void MpvPlayerEngine::setPropertyString(const char* name, const QString& value) {
    if (m_mpv) {
        mpv_set_property_string(m_mpv, name, value.toUtf8().constData());
    }
}

void MpvPlayerEngine::setPropertyDouble(const char* name, double value) {
    if (m_mpv) {
        mpv_set_property_async(m_mpv, 0, name, MPV_FORMAT_DOUBLE, &value);
    }
}

void MpvPlayerEngine::setPropertyFlag(const char* name, bool value) {
    if (m_mpv) {
        int flag = value ? 1 : 0;
        mpv_set_property_async(m_mpv, 0, name, MPV_FORMAT_FLAG, &flag);
    }
}

} // namespace memi::engine
