#include "ui/MainWindow.h"

#include "playlist/PlaylistParser.h"
#include "settings/ThemeManager.h"
#include "ui/AboutDialog.h"
#include "ui/ConvertDialog.h"
#include "ui/DlnaCastController.h"
#include "ui/DlnaCastDialog.h"
#include "ui/EqualizerDialog.h"
#include "ui/FormatsDialog.h"
#include "ui/LibraryDialog.h"
#include "ui/OpenUrlDialog.h"
#include "ui/RemoteMediaDialog.h"
#include "ui/SettingsDialog.h"
#include "ui/SubtitleSettingsDialog.h"
#include "ui/UiIcons.h"
#include "ui/VideoEffectsDialog.h"
#include "ui/YouTubeSearchDialog.h"

#include "app/SourcePrivacy.h"
#include <QApplication>
#include <QCloseEvent>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QIcon>
#include <QInputDialog>
#include <QLineEdit>
#include <QMenuBar>
#include <QMimeData>
#include <QScreen>
#include <QStatusBar>
#include <QStyle>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>
#include <chrono>
#include <cmath>

namespace memi::ui {

namespace {

QString trackPreferenceFolderForSource(const QString& source) {
    QFileInfo sourceInfo(source);
    QString path;
    if (sourceInfo.exists() && sourceInfo.isFile()) {
        path = sourceInfo.absoluteFilePath();
    } else {
        const QUrl url(source);
        if (!url.isLocalFile()) {
            return {};
        }
        path = url.toLocalFile();
    }

    const QFileInfo fileInfo(path);
    if (!fileInfo.exists() || !fileInfo.isFile()) {
        return {};
    }
    const QString canonicalFolder = fileInfo.canonicalPath();
    return QDir::cleanPath(canonicalFolder.isEmpty() ? fileInfo.absolutePath() : canonicalFolder);
}

QString normalizedTrackValue(const QString& value) {
    return value.trimmed().toCaseFolded();
}

const engine::TrackInfo* findPreferredTrack(const settings::TrackPreferenceSelection& preference,
                                            engine::TrackType type,
                                            const QList<engine::TrackInfo>& tracks) {
    const QString language = normalizedTrackValue(preference.language);
    const QString title = normalizedTrackValue(preference.title);
    const QString codec = normalizedTrackValue(preference.codec);
    const auto find = [&tracks, type](const auto& matches) -> const engine::TrackInfo* {
        for (const engine::TrackInfo& track : tracks) {
            if (track.type == type && matches(track)) {
                return &track;
            }
        }
        return nullptr;
    };

    if (!language.isEmpty() && !title.isEmpty()) {
        if (const auto* track = find([&](const engine::TrackInfo& candidate) {
                return normalizedTrackValue(candidate.lang) == language &&
                       normalizedTrackValue(candidate.title) == title;
            })) {
            return track;
        }
    }
    if (!language.isEmpty() && !codec.isEmpty()) {
        if (const auto* track = find([&](const engine::TrackInfo& candidate) {
                return normalizedTrackValue(candidate.lang) == language &&
                       normalizedTrackValue(candidate.codec) == codec;
            })) {
            return track;
        }
    }
    if (!language.isEmpty()) {
        if (const auto* track = find([&](const engine::TrackInfo& candidate) {
                return normalizedTrackValue(candidate.lang) == language;
            })) {
            return track;
        }
    }
    if (!title.isEmpty() && !codec.isEmpty()) {
        if (const auto* track = find([&](const engine::TrackInfo& candidate) {
                return normalizedTrackValue(candidate.title) == title &&
                       normalizedTrackValue(candidate.codec) == codec;
            })) {
            return track;
        }
    }
    if (!title.isEmpty()) {
        if (const auto* track = find([&](const engine::TrackInfo& candidate) {
                return normalizedTrackValue(candidate.title) == title;
            })) {
            return track;
        }
    }
    if (language.isEmpty() && title.isEmpty() && preference.ordinal >= 0) {
        int ordinal = 0;
        for (const engine::TrackInfo& track : tracks) {
            if (track.type != type) {
                continue;
            }
            if (ordinal++ == preference.ordinal) {
                return codec.isEmpty() || normalizedTrackValue(track.codec) == codec ? &track
                                                                                     : nullptr;
            }
        }
    }
    return nullptr;
}

settings::TrackPreferenceSelection makeTrackPreference(const engine::TrackInfo& selected,
                                                       const QList<engine::TrackInfo>& tracks) {
    settings::TrackPreferenceSelection preference;
    preference.configured = true;
    preference.language = selected.lang;
    preference.title = selected.title;
    preference.codec = selected.codec;
    preference.ordinal = 0;
    for (const engine::TrackInfo& track : tracks) {
        if (track.type != selected.type) {
            continue;
        }
        if (track.id == selected.id) {
            break;
        }
        ++preference.ordinal;
    }
    return preference;
}

settings::TrackPreferenceSelection disabledTrackPreference() {
    settings::TrackPreferenceSelection preference;
    preference.configured = true;
    preference.disabled = true;
    return preference;
}

} // namespace

using namespace std::chrono_literals;

MainWindow::MainWindow(const app::CliOptions& cliOpts, QWidget* parent)
    : QMainWindow(parent), m_settings(new settings::AppSettings(this)),
      m_shortcuts(new settings::ShortcutManager(this)),
      m_i18n(new settings::I18nManager(m_settings->language(), this)),
      m_updater(new settings::AppUpdater(m_settings, this)),
      m_mediaSession(new platform::MediaSessionBridge(this)),
      m_engine(new engine::MpvPlayerEngine(this)),
      m_framePreviewer(new engine::FramePreviewer(this)),
      m_spectrumExtractor(new engine::AudioSpectrumExtractor(this)),
      m_playlist(new playlist::PlaylistManager(this)) {
    m_dlnaCastController = new DlnaCastController(m_i18n, this);
    setWindowTitle(QStringLiteral("MeMiPlayer"));
    setWindowIcon(QIcon(QStringLiteral(":/icons/memiplayer.svg")));
    setAcceptDrops(true);
    setMouseTracking(true);
    resize(1200, 720);

    if (cliOpts.languageOverride) {
        m_i18n->setLanguage(*cliOpts.languageOverride);
    }

    auto* central = new QWidget(this);
    m_centralLayout = new QVBoxLayout(central);
    m_centralLayout->setContentsMargins(10, 8, 10, 10);
    m_centralLayout->setSpacing(7);

    // Unified glass navigation header
    m_topHeaderCard = new QFrame(central);
    m_topHeaderCard->setObjectName(QStringLiteral("topHeaderCard"));
    m_topHeaderCard->setAttribute(Qt::WA_StyledBackground, true);
    auto* hdrLay = new QHBoxLayout(m_topHeaderCard);
    hdrLay->setContentsMargins(12, 7, 12, 7);
    hdrLay->setSpacing(6);

    m_brandIconLbl = new QLabel(m_topHeaderCard);
    m_brandIconLbl->setObjectName(QStringLiteral("brandIconBadge"));
    m_brandIconLbl->setAttribute(Qt::WA_StyledBackground, true);
    m_brandIconLbl->setFixedSize(34, 34);
    m_brandIconLbl->setAlignment(Qt::AlignCenter);
    m_brandTitleLbl = new QLabel(QStringLiteral("MeMiPlayer"), m_topHeaderCard);
    m_brandTitleLbl->setObjectName(QStringLiteral("brandTitle"));
    m_versionBadge = new QLabel(m_topHeaderCard);
    m_versionBadge->setObjectName(QStringLiteral("versionBadge"));
    m_versionBadge->setFixedHeight(22);
    m_devBadge = new QLabel(QStringLiteral("DEV"), m_topHeaderCard);
    m_devBadge->setObjectName(QStringLiteral("devBadge"));
    m_devBadge->setFixedHeight(22);

    auto makeHeaderPill = [this](bool checkable = false) {
        auto* btn = new QToolButton(m_topHeaderCard);
        btn->setObjectName(QStringLiteral("navPill"));
        btn->setCheckable(checkable);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setFocusPolicy(Qt::StrongFocus);
        btn->setIconSize(QSize(16, 16));
        btn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        return btn;
    };

    m_navNowPlayingBtn = makeHeaderPill(true);
    m_navNowPlayingBtn->setChecked(true);
    m_navEqBtn = makeHeaderPill(true);
    m_navFxBtn = makeHeaderPill(false);
    m_navConvertBtn = makeHeaderPill(false);
    m_navQueueBtn = makeHeaderPill(true);

    m_navOpenBtn = makeHeaderPill(false);
    m_navFullscreenBtn = makeHeaderPill(false);
    m_navFullscreenBtn->setIcon(icons::make(icons::Name::Fullscreen));
    m_navFullscreenBtn->setToolButtonStyle(Qt::ToolButtonIconOnly);
    m_navMiniBtn = makeHeaderPill(true);
    m_navMiniBtn->setIcon(icons::make(icons::Name::MiniPlayer));
    m_navMiniBtn->setToolButtonStyle(Qt::ToolButtonIconOnly);

    m_updateBtn = new QToolButton(m_topHeaderCard);
    m_updateBtn->setObjectName(QStringLiteral("updateBtn"));
    m_updateBtn->setCursor(Qt::PointingHandCursor);
    m_updateBtn->setFocusPolicy(Qt::StrongFocus);

    m_navSettingsBtn = makeHeaderPill(true);

    hdrLay->addWidget(m_brandIconLbl);
    hdrLay->addWidget(m_brandTitleLbl);
    hdrLay->addWidget(m_versionBadge);
    hdrLay->addWidget(m_devBadge);
    hdrLay->addSpacing(10);
    hdrLay->addWidget(m_navNowPlayingBtn);
    hdrLay->addWidget(m_navEqBtn);
    hdrLay->addWidget(m_navFxBtn);
    hdrLay->addWidget(m_navConvertBtn);
    hdrLay->addWidget(m_navQueueBtn);
    hdrLay->addStretch(1);
    hdrLay->addWidget(m_navOpenBtn);
    hdrLay->addWidget(m_navFullscreenBtn);
    hdrLay->addWidget(m_navMiniBtn);
    hdrLay->addWidget(m_updateBtn);
    hdrLay->addWidget(m_navSettingsBtn);

    m_centralLayout->addWidget(m_topHeaderCard);

    m_mainPageStack = new QStackedWidget(central);
    m_playerPage = new QWidget(m_mainPageStack);
    auto* playerLayout = new QVBoxLayout(m_playerPage);
    playerLayout->setContentsMargins(0, 0, 0, 0);
    playerLayout->setSpacing(7);
    m_mainPageStack->addWidget(m_playerPage);

    m_splitter = new QSplitter(Qt::Horizontal, m_playerPage);
    m_splitter->setHandleWidth(8);
    m_viewportStack = new QStackedWidget(m_splitter);
    m_viewportStack->setObjectName(QStringLiteral("viewportSurface"));
    m_viewportStack->setAttribute(Qt::WA_StyledBackground, true);
    m_videoWidget = new engine::VideoWidget(m_engine, m_viewportStack);
    m_visualizer = new AudioVisualizerWidget(m_spectrumExtractor, m_viewportStack);
    m_viewportStack->addWidget(m_videoWidget);
    m_viewportStack->addWidget(m_visualizer);

    // Floating toast notification inside viewport
    m_toastLabel = new QLabel(m_viewportStack);
    m_toastLabel->setStyleSheet(QStringLiteral(
        "background-color: rgba(18, 22, 34, 220); color: #f8fafc; "
        "border: 1px solid #7c5cff; border-radius: 8px; padding: 8px 14px; font-weight: 600;"));
    m_toastLabel->hide();
    m_toastLabel->move(16, 16);

    m_volumeOsd = new QFrame(m_viewportStack);
    m_volumeOsd->setObjectName(QStringLiteral("volumeOsd"));
    m_volumeOsd->setAttribute(Qt::WA_StyledBackground, true);
    m_volumeOsd->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    m_volumeOsd->setFocusPolicy(Qt::NoFocus);
    auto* volumeOsdLayout = new QHBoxLayout(m_volumeOsd);
    volumeOsdLayout->setContentsMargins(14, 9, 14, 9);
    volumeOsdLayout->setSpacing(8);

    m_volumeOsdIcon = new QLabel(m_volumeOsd);
    m_volumeOsdIcon->setPixmap(icons::make(icons::Name::Volume).pixmap(22, 22));
    m_volumeOsdIcon->setAlignment(Qt::AlignCenter);
    m_volumeOsdIcon->setFixedSize(24, 24);
    m_volumeOsdIcon->setAccessibleName(m_i18n->trKey(QStringLiteral("ctrl.volume")));
    volumeOsdLayout->addWidget(m_volumeOsdIcon);

    m_volumeOsdPercent = new QLabel(QStringLiteral("100%"), m_volumeOsd);
    m_volumeOsdPercent->setObjectName(QStringLiteral("volumeOsdPercent"));
    m_volumeOsdPercent->setAlignment(Qt::AlignCenter);
    volumeOsdLayout->addWidget(m_volumeOsdPercent);
    m_volumeOsd->adjustSize();
    m_volumeOsd->hide();

    m_playlistPanel = new PlaylistPanel(m_playlist, m_i18n, m_splitter);
    m_splitter->addWidget(m_viewportStack);
    m_splitter->addWidget(m_playlistPanel);
    m_splitter->setStretchFactor(0, 1);
    m_splitter->setStretchFactor(1, 0);

    m_controlsBar = new PlayerControlsBar(m_i18n, m_playerPage);
    playerLayout->addWidget(m_splitter, 1);
    playerLayout->addWidget(m_controlsBar);
    m_centralLayout->addWidget(m_mainPageStack, 1);
    setCentralWidget(central);

    createMenusAndActions();
    setupConnections();
    m_mediaSession->start(this);
    applySavedSettings();
    applyShortcuts();
    retranslateUi();

    m_toastTimer.setSingleShot(true);
    m_toastTimer.setInterval(3800ms);
    connect(&m_toastTimer, &QTimer::timeout, m_toastLabel, &QLabel::hide);
    m_volumeOsdTimer.setSingleShot(true);
    m_volumeOsdTimer.setInterval(1200ms);
    connect(&m_volumeOsdTimer, &QTimer::timeout, m_volumeOsd, &QWidget::hide);

    m_resumeSaveTimer.setInterval(5000ms);
    connect(&m_resumeSaveTimer, &QTimer::timeout, this, &MainWindow::saveCurrentResumePosition);
    m_resumeSaveTimer.start();

    m_sleepTimer.setSingleShot(true);
    connect(&m_sleepTimer, &QTimer::timeout, this, [this]() {
        m_sleepAtEndOfTrack = false;
        saveCurrentResumePosition();
        m_engine->stop();
        showToast(m_i18n->trKey(QStringLiteral("sleep.timer_finished")));
    });

    m_fullscreenHideTimer.setSingleShot(true);
    m_fullscreenHideTimer.setInterval(2500ms);
    connect(&m_fullscreenHideTimer, &QTimer::timeout, this, [this]() {
        if (m_isFullscreen && m_engine->state() == engine::PlaybackState::Playing) {
            m_controlsBar->hide();
            m_videoWidget->setCursor(Qt::BlankCursor);
        }
    });

    const QByteArray geom = m_settings->mainWindowGeometry();
    if (!geom.isEmpty()) {
        restoreGeometry(geom);
    }

    if (!m_engine->isInitialized()) {
        showToast(QStringLiteral("Failed to initialize libmpv engine."), ToastLevel::Error);
    }

    if (m_settings->autoUpdateCheckEnabled()) {
        QTimer::singleShot(4000ms, this, [this]() { m_updater->checkForUpdates(false); });
    }

    if (!cliOpts.inputs.isEmpty()) {
        openSources(cliOpts.inputs, cliOpts.enqueue ? OpenMode::Enqueue : OpenMode::Replace,
                    cliOpts.noResume ? ResumePolicy::SkipResume : ResumePolicy::AllowResume);
    }
    if (cliOpts.startMiniPlayer) {
        onToggleMiniPlayer();
    } else if (cliOpts.startFullscreen) {
        onToggleFullscreen();
    }
}

MainWindow::~MainWindow() = default;

void MainWindow::createMenusAndActions() {
    auto* bar = menuBar();

    m_fileMenu = bar->addMenu(QString());
    m_openFileAct = m_fileMenu->addAction(QString());
    m_openFolderAct = m_fileMenu->addAction(QString());
    m_openUrlAct = m_fileMenu->addAction(QString());
    m_youtubeSearchAct = m_fileMenu->addAction(QString());
    m_remoteMediaAct = m_fileMenu->addAction(QString());
    m_recentMenu = m_fileMenu->addMenu(QString());
    m_fileMenu->addSeparator();
    m_convertAct = m_fileMenu->addAction(QString());
    m_fileMenu->addSeparator();
    m_quitAct = m_fileMenu->addAction(QString());

    m_playbackMenu = bar->addMenu(QString());
    m_playPauseAct = m_playbackMenu->addAction(QString());
    m_stopAct = m_playbackMenu->addAction(QString());
    m_prevAct = m_playbackMenu->addAction(QString());
    m_nextAct = m_playbackMenu->addAction(QString());
    m_playbackMenu->addSeparator();
    m_seekBackAct = m_playbackMenu->addAction(QString());
    m_seekFwdAct = m_playbackMenu->addAction(QString());
    m_speedMenu = m_playbackMenu->addMenu(QString());
    for (double spd : {0.25, 0.5, 0.75, 1.0, 1.25, 1.5, 2.0, 3.0, 4.0}) {
        QAction* act = m_speedMenu->addAction(QStringLiteral("%1x").arg(spd, 0, 'g', 3));
        connect(act, &QAction::triggered, this, [this, spd]() {
            m_engine->setSpeed(spd);
            m_settings->setSpeed(spd);
        });
    }
    m_chaptersMenu = m_playbackMenu->addMenu(QString());
    m_playbackMenu->addSeparator();
    m_abSetAAct = m_playbackMenu->addAction(QString());
    m_abSetBAct = m_playbackMenu->addAction(QString());
    m_abClearAct = m_playbackMenu->addAction(QString());
    m_exportClipAct = m_playbackMenu->addAction(QString());
    m_playbackMenu->addSeparator();
    m_addBookmarkAct = m_playbackMenu->addAction(QString());
    m_bookmarksMenu = m_playbackMenu->addMenu(QString());
    m_sleepTimerMenu = m_playbackMenu->addMenu(QString());
    const auto addSleepChoice = [this](const QString& key, const int minutes) {
        QAction* action = m_sleepTimerMenu->addAction(m_i18n->trKey(key));
        connect(action, &QAction::triggered, this, [this, minutes]() {
            m_sleepAtEndOfTrack = false;
            m_sleepTimer.start(minutes * 60 * 1000);
            showToast(m_i18n->trKey(QStringLiteral("sleep.timer_started")).arg(minutes));
        });
    };
    addSleepChoice(QStringLiteral("sleep.15_minutes"), 15);
    addSleepChoice(QStringLiteral("sleep.30_minutes"), 30);
    addSleepChoice(QStringLiteral("sleep.60_minutes"), 60);
    QAction* customSleepAction =
        m_sleepTimerMenu->addAction(m_i18n->trKey(QStringLiteral("sleep.custom")));
    connect(customSleepAction, &QAction::triggered, this, [this]() {
        bool accepted = false;
        const int minutes = QInputDialog::getInt(
            this, m_i18n->trKey(QStringLiteral("menu.sleep_timer")),
            m_i18n->trKey(QStringLiteral("sleep.custom_prompt")), 30, 1, 1440, 1, &accepted);
        if (accepted) {
            m_sleepAtEndOfTrack = false;
            m_sleepTimer.start(minutes * 60 * 1000);
            showToast(m_i18n->trKey(QStringLiteral("sleep.timer_started")).arg(minutes));
        }
    });
    QAction* endOfTrackSleepAction =
        m_sleepTimerMenu->addAction(m_i18n->trKey(QStringLiteral("sleep.end_of_track")));
    connect(endOfTrackSleepAction, &QAction::triggered, this, [this]() {
        m_sleepTimer.stop();
        m_sleepAtEndOfTrack = true;
        showToast(m_i18n->trKey(QStringLiteral("sleep.end_of_track_set")));
    });
    QAction* cancelSleepAction =
        m_sleepTimerMenu->addAction(m_i18n->trKey(QStringLiteral("sleep.cancel")));
    connect(cancelSleepAction, &QAction::triggered, this, [this]() {
        m_sleepTimer.stop();
        m_sleepAtEndOfTrack = false;
        showToast(m_i18n->trKey(QStringLiteral("sleep.cancelled")));
    });

    m_audioMenu = bar->addMenu(QString());
    m_muteAct = m_audioMenu->addAction(QString());
    m_muteAct->setCheckable(true);
    m_audioTrackMenu = m_audioMenu->addMenu(QString());
    m_audioMenu->addSeparator();
    m_eqAct = m_audioMenu->addAction(QString());
    m_toggleVisualizerAct = m_audioMenu->addAction(QString());
    m_toggleVisualizerAct->setCheckable(true);

    m_videoMenu = bar->addMenu(QString());
    m_fullscreenAct = m_videoMenu->addAction(QString());
    m_fullscreenAct->setCheckable(true);
    m_onTopAct = m_videoMenu->addAction(QString());
    m_onTopAct->setCheckable(true);
    m_miniAct = m_videoMenu->addAction(QString());
    m_miniAct->setCheckable(true);
    m_pipAct = m_videoMenu->addAction(QString());
    m_pipAct->setCheckable(true);
    m_videoMenu->addSeparator();
    m_aspectMenu = m_videoMenu->addMenu(QString());
    for (const auto ratio :
         {engine::AspectRatio::Auto, engine::AspectRatio::Ratio16_9, engine::AspectRatio::Ratio4_3,
          engine::AspectRatio::Ratio21_9, engine::AspectRatio::Ratio1_1}) {
        QAction* act = m_aspectMenu->addAction(engine::aspectRatioToString(ratio));
        connect(act, &QAction::triggered, this, [this, ratio]() {
            auto f = m_settings->videoFilters();
            f.aspectRatio = ratio;
            m_settings->setVideoFilters(f);
            m_engine->applyVideoFilters(f);
        });
    }
    m_deinterlaceAct = m_videoMenu->addAction(QString());
    m_deinterlaceAct->setCheckable(true);
    m_videoEffectsAct = m_videoMenu->addAction(QString());
    m_videoMenu->addSeparator();
    m_screenshotAct = m_videoMenu->addAction(QString());

    m_subMenu = bar->addMenu(QString());
    m_loadSubAct = m_subMenu->addAction(QString());
    m_searchSubtitlesAct = m_subMenu->addAction(QString());
    m_subMenu->addSeparator();
    m_subDelayDownAct = m_subMenu->addAction(QString());
    m_subDelayUpAct = m_subMenu->addAction(QString());
    m_subDelayResetAct = m_subMenu->addAction(QString());
    m_subTrackMenu = m_subMenu->addMenu(QString());
    m_subSettingsAct = m_subMenu->addAction(QString());

    m_playlistMenu = bar->addMenu(QString());
    m_togglePlaylistAct = m_playlistMenu->addAction(QString());
    m_togglePlaylistAct->setCheckable(true);
    m_loadPlaylistAct = m_playlistMenu->addAction(QString());
    m_savePlaylistAct = m_playlistMenu->addAction(QString());
    m_clearPlaylistAct = m_playlistMenu->addAction(QString());
    m_libraryAct = m_playlistMenu->addAction(QString());

    m_toolsMenu = bar->addMenu(QString());
    m_themeMenu = m_toolsMenu->addMenu(QString());
    m_themeDarkAct = m_themeMenu->addAction(QString());
    m_themeLightAct = m_themeMenu->addAction(QString());
    m_langMenu = m_toolsMenu->addMenu(QString());
    m_langPlAct = m_langMenu->addAction(QString());
    m_langEnAct = m_langMenu->addAction(QString());
    m_toolsMenu->addSeparator();
    m_castAct = m_toolsMenu->addAction(QString());
    m_stopCastingAct = m_toolsMenu->addAction(QString());
    m_toolsMenu->addSeparator();
    m_settingsAct = m_toolsMenu->addAction(QString());

    m_helpMenu = bar->addMenu(QString());
    m_formatsAct = m_helpMenu->addAction(QString());
    m_checkUpdatesAct = m_helpMenu->addAction(QString());
    m_aboutAct = m_helpMenu->addAction(QString());
}

void MainWindow::setupConnections() {
    // Menu actions
    connect(m_openFileAct, &QAction::triggered, this, &MainWindow::onOpenFiles);
    connect(m_openFolderAct, &QAction::triggered, this, &MainWindow::onOpenFolder);
    connect(m_openUrlAct, &QAction::triggered, this, &MainWindow::onOpenUrl);
    connect(m_youtubeSearchAct, &QAction::triggered, this, &MainWindow::onSearchYouTube);
    connect(m_remoteMediaAct, &QAction::triggered, this, &MainWindow::onOpenRemoteMedia);
    connect(m_convertAct, &QAction::triggered, this, &MainWindow::onShowConvertDialog);
    connect(m_quitAct, &QAction::triggered, this, &QWidget::close);

    connect(m_playPauseAct, &QAction::triggered, m_engine,
            &engine::MpvPlayerEngine::togglePlayPause);
    connect(m_stopAct, &QAction::triggered, m_engine, &engine::MpvPlayerEngine::stop);
    connect(m_prevAct, &QAction::triggered, this, [this]() { m_playlist->previousIndex(); });
    connect(m_nextAct, &QAction::triggered, this,
            [this]() { m_playlist->nextIndex(playlist::AdvanceReason::Manual); });
    connect(m_seekBackAct, &QAction::triggered, this, [this]() {
        m_engine->seekRelative(-10.0);
        showToast(QStringLiteral("-10 s"));
    });
    connect(m_seekFwdAct, &QAction::triggered, this, [this]() {
        m_engine->seekRelative(10.0);
        showToast(QStringLiteral("+10 s"));
    });

    connect(m_muteAct, &QAction::triggered, this,
            [this](bool checked) { m_engine->setMuted(checked); });
    connect(m_eqAct, &QAction::triggered, this, &MainWindow::onShowEqualizer);
    connect(m_toggleVisualizerAct, &QAction::triggered, this, &MainWindow::onToggleVisualizer);

    connect(m_fullscreenAct, &QAction::triggered, this, &MainWindow::onToggleFullscreen);
    connect(m_onTopAct, &QAction::triggered, this, &MainWindow::onToggleAlwaysOnTop);
    connect(m_miniAct, &QAction::triggered, this, &MainWindow::onToggleMiniPlayer);
    connect(m_pipAct, &QAction::triggered, this, &MainWindow::onTogglePictureInPicture);
    connect(m_abSetAAct, &QAction::triggered, this, &MainWindow::onSetLoopA);
    connect(m_abSetBAct, &QAction::triggered, this, &MainWindow::onSetLoopB);
    connect(m_abClearAct, &QAction::triggered, this, &MainWindow::onClearAbLoop);
    connect(m_exportClipAct, &QAction::triggered, this, &MainWindow::onExportAbClip);
    connect(m_addBookmarkAct, &QAction::triggered, this, &MainWindow::onAddBookmark);
    connect(m_bookmarksMenu, &QMenu::aboutToShow, this, &MainWindow::rebuildBookmarksMenu);
    m_controlsBar->setBookmarksMenu(m_bookmarksMenu);
    connect(m_searchSubtitlesAct, &QAction::triggered, this, &MainWindow::onSearchSubtitles);
    connect(m_subDelayDownAct, &QAction::triggered, this,
            [this]() { onAdjustSubtitleDelay(-0.1); });
    connect(m_subDelayUpAct, &QAction::triggered, this, [this]() { onAdjustSubtitleDelay(0.1); });
    connect(m_subDelayResetAct, &QAction::triggered, this, [this]() {
        const auto current = m_settings->subtitleSettings();
        onAdjustSubtitleDelay(-current.delaySeconds);
    });
    connect(m_deinterlaceAct, &QAction::triggered, this, [this](bool checked) {
        auto f = m_settings->videoFilters();
        f.deinterlace = checked;
        m_settings->setVideoFilters(f);
        m_engine->applyVideoFilters(f);
    });
    connect(m_videoEffectsAct, &QAction::triggered, this, &MainWindow::onShowVideoEffects);
    connect(m_screenshotAct, &QAction::triggered, this, &MainWindow::onTakeScreenshot);

    connect(m_loadSubAct, &QAction::triggered, this, &MainWindow::onLoadSubtitleFile);
    connect(m_subSettingsAct, &QAction::triggered, this, &MainWindow::onShowSubtitleSettings);

    connect(m_togglePlaylistAct, &QAction::triggered, this, &MainWindow::onTogglePlaylist);
    connect(m_loadPlaylistAct, &QAction::triggered, this, &MainWindow::onLoadPlaylist);
    connect(m_savePlaylistAct, &QAction::triggered, this, &MainWindow::onSavePlaylist);
    connect(m_clearPlaylistAct, &QAction::triggered, m_playlist, &playlist::PlaylistManager::clear);
    connect(m_libraryAct, &QAction::triggered, this, &MainWindow::onShowLibrary);
    connect(m_castAct, &QAction::triggered, this, &MainWindow::onCastToDlna);
    connect(m_stopCastingAct, &QAction::triggered, m_dlnaCastController,
            &DlnaCastController::stopCast);

    connect(m_themeDarkAct, &QAction::triggered, this, [this]() {
        m_settings->setTheme(settings::ThemeMode::Dark);
        settings::ThemeManager::applyTheme(*qApp, m_settings->themePreset());
    });
    connect(m_themeLightAct, &QAction::triggered, this, [this]() {
        m_settings->setTheme(settings::ThemeMode::Light);
        settings::ThemeManager::applyTheme(*qApp, m_settings->themePreset());
    });
    connect(m_langPlAct, &QAction::triggered, this, [this]() {
        m_settings->setLanguage(settings::AppLanguage::Polish);
        m_i18n->setLanguage(settings::AppLanguage::Polish);
    });
    connect(m_langEnAct, &QAction::triggered, this, [this]() {
        m_settings->setLanguage(settings::AppLanguage::English);
        m_i18n->setLanguage(settings::AppLanguage::English);
    });
    connect(m_settingsAct, &QAction::triggered, this, &MainWindow::onShowSettings);
    connect(m_formatsAct, &QAction::triggered, this, &MainWindow::onShowFormats);
    connect(m_checkUpdatesAct, &QAction::triggered, this, &MainWindow::onShowUpdates);
    connect(m_aboutAct, &QAction::triggered, this, &MainWindow::onShowAbout);

    // Auralune top header pills
    connect(m_navNowPlayingBtn, &QToolButton::clicked, this, [this]() {
        m_navNowPlayingBtn->setChecked(true);
        if (m_settingsPage) {
            m_settingsPage->reject();
        }
        m_mainPageStack->setCurrentWidget(m_playerPage);
        m_navSettingsBtn->setChecked(false);
        if (m_engine->state() == engine::PlaybackState::Stopped && m_playlist->count() == 0) {
            onOpenFiles();
        } else {
            m_viewportStack->setFocus();
        }
    });
    connect(m_navEqBtn, &QToolButton::clicked, this, &MainWindow::onShowEqualizer);
    connect(m_navFxBtn, &QToolButton::clicked, this, &MainWindow::onShowVideoEffects);
    connect(m_navConvertBtn, &QToolButton::clicked, this, &MainWindow::onShowConvertDialog);
    connect(m_navQueueBtn, &QToolButton::clicked, this, &MainWindow::onTogglePlaylist);
    connect(m_navOpenBtn, &QToolButton::clicked, this, &MainWindow::onOpenFiles);
    connect(m_navFullscreenBtn, &QToolButton::clicked, this, &MainWindow::onToggleFullscreen);
    connect(m_navMiniBtn, &QToolButton::clicked, this, &MainWindow::onToggleMiniPlayer);
    connect(m_navSettingsBtn, &QToolButton::clicked, this, &MainWindow::onShowSettings);
    connect(m_updateBtn, &QToolButton::clicked, this, &MainWindow::onShowUpdates);
    connect(m_updater, &settings::AppUpdater::stateChanged, this, &MainWindow::refreshUpdateButton);

    connect(m_i18n, &settings::I18nManager::languageChanged, this, &MainWindow::retranslateUi);
    connect(m_shortcuts, &settings::ShortcutManager::shortcutsChanged, this,
            &MainWindow::applyShortcuts);

    // OS Media Session bridge (MPRIS / SMTC / macOS Now Playing)
    connect(m_mediaSession, &platform::MediaSessionBridge::playRequested, m_engine,
            &engine::MpvPlayerEngine::play);
    connect(m_mediaSession, &platform::MediaSessionBridge::pauseRequested, m_engine,
            &engine::MpvPlayerEngine::pause);
    connect(m_mediaSession, &platform::MediaSessionBridge::playPauseRequested, m_engine,
            &engine::MpvPlayerEngine::togglePlayPause);
    connect(m_mediaSession, &platform::MediaSessionBridge::stopRequested, m_engine,
            &engine::MpvPlayerEngine::stop);
    connect(m_mediaSession, &platform::MediaSessionBridge::nextRequested, this,
            [this]() { m_playlist->nextIndex(playlist::AdvanceReason::Manual); });
    connect(m_mediaSession, &platform::MediaSessionBridge::previousRequested, this,
            [this]() { m_playlist->previousIndex(); });
    connect(m_mediaSession, &platform::MediaSessionBridge::seekRelativeRequested, this,
            [this](double offsetSec) {
                m_engine->seekRelative(offsetSec);
                m_mediaSession->notifySeeked(m_engine->position() + offsetSec);
            });
    connect(m_mediaSession, &platform::MediaSessionBridge::seekAbsoluteRequested, this,
            [this](double posSec) {
                m_engine->seekAbsolute(posSec);
                m_mediaSession->notifySeeked(posSec);
            });
    connect(m_mediaSession, &platform::MediaSessionBridge::volumeChangeRequested, this,
            [this](double normVol) {
                const int vol = std::clamp(static_cast<int>(std::lround(normVol * 100.0)), 0, 150);
                applyVolumeChange(vol);
            });
    connect(m_mediaSession, &platform::MediaSessionBridge::loopModeRequested, m_playlist,
            &playlist::PlaylistManager::setRepeatMode);
    connect(m_mediaSession, &platform::MediaSessionBridge::shuffleRequested, m_playlist,
            &playlist::PlaylistManager::setShuffleEnabled);
    connect(m_mediaSession, &platform::MediaSessionBridge::rateRequested, this,
            [this](double rate) {
                const double clamped = std::clamp(rate, 0.25, 4.0);
                m_engine->setSpeed(clamped);
                m_settings->setSpeed(clamped);
            });
    connect(m_mediaSession, &platform::MediaSessionBridge::raiseRequested, this, [this]() {
        if (isMinimized()) {
            showNormal();
        }
        raise();
        activateWindow();
    });
    connect(m_mediaSession, &platform::MediaSessionBridge::quitRequested, this, &QWidget::close);

    // Controls bar
    connect(m_controlsBar, &PlayerControlsBar::playPauseClicked, m_engine,
            &engine::MpvPlayerEngine::togglePlayPause);
    connect(m_controlsBar, &PlayerControlsBar::stopClicked, m_engine,
            &engine::MpvPlayerEngine::stop);
    connect(m_controlsBar, &PlayerControlsBar::prevClicked, this,
            [this]() { m_playlist->previousIndex(); });
    connect(m_controlsBar, &PlayerControlsBar::nextClicked, this,
            [this]() { m_playlist->nextIndex(playlist::AdvanceReason::Manual); });
    connect(m_controlsBar, &PlayerControlsBar::seekRequested, m_engine,
            &engine::MpvPlayerEngine::seekAbsolute);
    connect(m_controlsBar, &PlayerControlsBar::hoverTimeChanged, m_framePreviewer,
            &engine::FramePreviewer::requestFrame);
    connect(m_controlsBar, &PlayerControlsBar::volumeChanged, this,
            [this](int vol) { applyVolumeChange(vol); });
    connect(m_controlsBar, &PlayerControlsBar::muteToggled, this, [this]() {
        const bool next = !m_engine->isMuted();
        m_engine->setMuted(next);
        m_settings->setMuted(next);
        showVolumeOsd(m_engine->volume());
    });
    connect(m_controlsBar, &PlayerControlsBar::speedSelected, this, [this](double rate) {
        m_engine->setSpeed(rate);
        m_settings->setSpeed(rate);
    });
    connect(m_controlsBar, &PlayerControlsBar::shuffleToggled, this,
            [this]() { m_playlist->setShuffleEnabled(!m_playlist->isShuffleEnabled()); });
    connect(m_controlsBar, &PlayerControlsBar::repeatCycled, m_playlist,
            &playlist::PlaylistManager::cycleRepeatMode);
    connect(m_controlsBar, &PlayerControlsBar::playlistToggled, this,
            &MainWindow::onTogglePlaylist);
    connect(m_controlsBar, &PlayerControlsBar::equalizerClicked, this,
            &MainWindow::onShowEqualizer);
    connect(m_controlsBar, &PlayerControlsBar::videoEffectsClicked, this,
            &MainWindow::onShowVideoEffects);
    connect(m_controlsBar, &PlayerControlsBar::loopPointAClicked, this, &MainWindow::onSetLoopA);
    connect(m_controlsBar, &PlayerControlsBar::loopPointBClicked, this, &MainWindow::onSetLoopB);
    connect(m_controlsBar, &PlayerControlsBar::loopClearClicked, this, &MainWindow::onClearAbLoop);
    connect(m_controlsBar, &PlayerControlsBar::bookmarkClicked, this, &MainWindow::onQuickBookmark);
    connect(m_controlsBar, &PlayerControlsBar::exportClipClicked, this,
            &MainWindow::onExportAbClip);
    connect(m_controlsBar, &PlayerControlsBar::convertClicked, this,
            &MainWindow::onShowConvertDialog);
    connect(m_controlsBar, &PlayerControlsBar::alwaysOnTopToggled, this,
            &MainWindow::onToggleAlwaysOnTop);
    connect(m_controlsBar, &PlayerControlsBar::miniPlayerToggled, this,
            &MainWindow::onToggleMiniPlayer);
    connect(m_controlsBar, &PlayerControlsBar::pipToggled, this,
            &MainWindow::onTogglePictureInPicture);
    connect(m_controlsBar, &PlayerControlsBar::fullscreenToggled, this,
            &MainWindow::onToggleFullscreen);
    connect(m_controlsBar, &PlayerControlsBar::subtitleClicked, this,
            &MainWindow::onLoadSubtitleFile);
    connect(m_controlsBar, &PlayerControlsBar::screenshotClicked, this,
            &MainWindow::onTakeScreenshot);

    // Video widget gestures & frame previewer
    connect(m_videoWidget, &engine::VideoWidget::doubleClicked, this,
            &MainWindow::onToggleFullscreen);
    connect(m_videoWidget, &engine::VideoWidget::middleClicked, m_engine,
            &engine::MpvPlayerEngine::togglePlayPause);
    connect(m_videoWidget, &engine::VideoWidget::wheelScrolled, this,
            [this](int dy, int dx, Qt::KeyboardModifiers mods) {
                if (std::abs(dx) > std::abs(dy) && std::abs(dx) >= 15) {
                    const double offset = (dx < 0) ? 3.0 : -3.0;
                    m_engine->seekRelative(offset);
                    showToast(offset > 0 ? QStringLiteral("+3 s") : QStringLiteral("-3 s"));
                    return;
                }
                if (dy == 0) {
                    return;
                }
                if (mods & Qt::ControlModifier) {
                    const double offset = (dy > 0) ? 5.0 : -5.0;
                    m_engine->seekRelative(offset);
                    showToast(offset > 0 ? QStringLiteral("+5 s") : QStringLiteral("-5 s"));
                } else {
                    const int step = (dy > 0) ? 5 : -5;
                    const int vol = std::clamp(m_engine->volume() + step, 0, 150);
                    applyVolumeChange(vol);
                }
            });
    connect(m_videoWidget, &engine::VideoWidget::dragMoveRequested, this,
            [this](const QPoint& globalDelta) {
                if (m_isPipMode) {
                    move(pos() + globalDelta);
                }
            });
    connect(m_videoWidget, &engine::VideoWidget::contextMenuRequested, this,
            &MainWindow::onContextMenuRequested);
    connect(m_videoWidget, &engine::VideoWidget::filesDropped, this,
            [this](const QStringList& paths) { openSources(paths, OpenMode::Replace); });
    connect(m_framePreviewer, &engine::FramePreviewer::frameReady, m_controlsBar->seekSlider(),
            &SeekPreviewSlider::showPreviewFrame);

    // Playlist panel & manager
    connect(m_playlistPanel, &PlaylistPanel::itemActivated, m_playlist,
            &playlist::PlaylistManager::selectIndex);
    connect(m_playlistPanel, &PlaylistPanel::addFilesRequested, this, &MainWindow::onOpenFiles);
    connect(m_playlistPanel, &PlaylistPanel::loadPlaylistRequested, this,
            &MainWindow::onLoadPlaylist);
    connect(m_playlistPanel, &PlaylistPanel::savePlaylistRequested, this,
            &MainWindow::onSavePlaylist);
    connect(m_playlist, &playlist::PlaylistManager::currentItemChanged, this,
            &MainWindow::onCurrentPlaylistItemChanged);
    connect(m_playlist, &playlist::PlaylistManager::shuffleChanged, this, [this](bool enabled) {
        m_controlsBar->setShuffle(enabled);
        syncNextGaplessTrack();
        syncMediaSession();
    });
    connect(m_playlist, &playlist::PlaylistManager::repeatModeChanged, this,
            [this](playlist::RepeatMode mode) {
                m_controlsBar->setRepeatMode(mode);
                syncNextGaplessTrack();
                syncMediaSession();
            });
    connect(m_playlist, &playlist::PlaylistManager::playlistModified, this, [this]() {
        syncNextGaplessTrack();
        refreshHeaderQueueLabel();
        syncMediaSession();
    });

    // Engine signals
    connect(m_engine, &engine::MpvPlayerEngine::stateChanged, this,
            [this](engine::PlaybackState st) {
                m_controlsBar->setPlaybackState(st);
                m_visualizer->setPlaying(st == engine::PlaybackState::Playing);
                updateWindowTitle();
                syncMediaSession();
                if (st == engine::PlaybackState::Playing) {
                    statusBar()->showMessage(m_i18n->trKey(QStringLiteral("status.playing")));
                } else if (st == engine::PlaybackState::Paused) {
                    statusBar()->showMessage(m_i18n->trKey(QStringLiteral("status.paused")));
                } else if (st == engine::PlaybackState::Loading) {
                    statusBar()->showMessage(m_i18n->trKey(QStringLiteral("status.loading")));
                } else {
                    statusBar()->showMessage(m_i18n->trKey(QStringLiteral("status.stopped")));
                }
            });
    connect(m_engine, &engine::MpvPlayerEngine::positionChanged, this, [this](double pos) {
        m_controlsBar->setPosition(pos, m_engine->duration());
        m_visualizer->setPositionSeconds(pos);
        if (m_loopA && m_loopB && *m_loopB > *m_loopA + 0.1 && pos >= *m_loopB) {
            m_engine->seekAbsolute(*m_loopA);
        }
        syncMediaSession();
    });
    connect(m_engine, &engine::MpvPlayerEngine::durationChanged, this, [this](double dur) {
        m_controlsBar->setPosition(m_engine->position(), dur);
        if (m_playlist->currentIndex() >= 0 && dur > 0.0) {
            m_playlist->model()->updateDuration(m_playlist->currentIndex(), dur);
        }
        syncMediaSession();
    });
    connect(m_engine, &engine::MpvPlayerEngine::volumeChanged, this, [this](int vol) {
        m_controlsBar->setVolume(vol);
        syncMediaSession();
    });
    connect(m_engine, &engine::MpvPlayerEngine::mutedChanged, this, [this](bool m) {
        m_controlsBar->setMuted(m);
        m_muteAct->setChecked(m);
        syncMediaSession();
    });
    connect(m_engine, &engine::MpvPlayerEngine::speedChanged, this, [this](double rate) {
        m_controlsBar->setSpeed(rate);
        syncMediaSession();
    });
    connect(m_engine, &engine::MpvPlayerEngine::mediaLoaded, this, &MainWindow::onMediaLoaded);
    connect(m_engine, &engine::MpvPlayerEngine::gaplessTrackAdvanced, this, [this](const QString&) {
        saveCurrentResumePosition();
        m_suppressNextEngineLoad = true;
        m_playlist->nextIndex(playlist::AdvanceReason::AutoEndOfFile);
    });
    connect(m_engine, &engine::MpvPlayerEngine::metadataChanged, this,
            &MainWindow::onMetadataChanged);
    connect(m_engine, &engine::MpvPlayerEngine::tracksChanged, this, &MainWindow::onTracksChanged);
    connect(m_engine, &engine::MpvPlayerEngine::chaptersChanged, this,
            &MainWindow::onChaptersChanged);
    connect(m_engine, &engine::MpvPlayerEngine::endOfFileReached, this,
            &MainWindow::onEndOfFileReached);
    connect(m_engine, &engine::MpvPlayerEngine::errorOccurred, this, &MainWindow::onEngineError);
    connect(m_engine, &engine::MpvPlayerEngine::screenshotSaved, this, [this](const QString& p) {
        showToast(m_i18n->trKey(QStringLiteral("status.screenshot")).arg(p));
    });
}

void MainWindow::applySavedSettings() {
    settings::ThemeManager::applyTheme(*qApp, m_settings->themePreset());
    m_engine->setHwAccelMode(m_settings->hwAccelMode());
    m_engine->setYtDlpMaxHeight(m_settings->ytDlpMaxHeight());
    m_engine->setGaplessEnabled(m_settings->gaplessPlaybackEnabled());
    m_engine->setVolume(m_settings->volume());
    m_engine->setMuted(m_settings->isMuted());
    m_engine->setSpeed(m_settings->speed());
    m_engine->applyVideoFilters(m_settings->videoFilters());
    m_engine->applyAudioEqualizer(m_settings->audioEqualizer());
    m_engine->applySubtitleSettings(m_settings->subtitleSettings());

    const bool plVisible = m_settings->playlistVisible();
    m_playlistPanel->setVisible(plVisible);
    m_togglePlaylistAct->setChecked(plVisible);
    m_controlsBar->setPlaylistVisible(plVisible);
    if (m_navQueueBtn) {
        m_navQueueBtn->setChecked(plVisible);
    }
    m_deinterlaceAct->setChecked(m_settings->videoFilters().deinterlace);
    m_toggleVisualizerAct->setChecked(m_forceVisualizer);
    rebuildRecentMenu();
    refreshBranding();
    refreshDspBadges();
    refreshHeaderQueueLabel();
    applyLayoutMode();
    syncMediaSession();
}

void MainWindow::applyShortcuts() {
    qDeleteAll(m_dynamicShortcuts);
    m_dynamicShortcuts.clear();

    m_playPauseAct->setShortcut(m_shortcuts->shortcut(QStringLiteral("play_pause")));
    m_stopAct->setShortcut(m_shortcuts->shortcut(QStringLiteral("stop")));
    m_prevAct->setShortcut(m_shortcuts->shortcut(QStringLiteral("prev_track")));
    m_nextAct->setShortcut(m_shortcuts->shortcut(QStringLiteral("next_track")));
    m_seekBackAct->setShortcut(m_shortcuts->shortcut(QStringLiteral("seek_backward")));
    m_seekFwdAct->setShortcut(m_shortcuts->shortcut(QStringLiteral("seek_forward")));
    m_muteAct->setShortcut(m_shortcuts->shortcut(QStringLiteral("mute")));
    m_fullscreenAct->setShortcut(m_shortcuts->shortcut(QStringLiteral("fullscreen")));
    m_miniAct->setShortcut(m_shortcuts->shortcut(QStringLiteral("mini_player")));
    m_pipAct->setShortcut(m_shortcuts->shortcut(QStringLiteral("pip_mode")));
    m_abSetAAct->setShortcut(m_shortcuts->shortcut(QStringLiteral("ab_set_a")));
    m_abSetBAct->setShortcut(m_shortcuts->shortcut(QStringLiteral("ab_set_b")));
    m_abClearAct->setShortcut(m_shortcuts->shortcut(QStringLiteral("ab_clear")));
    m_onTopAct->setShortcut(m_shortcuts->shortcut(QStringLiteral("always_on_top")));
    m_screenshotAct->setShortcut(m_shortcuts->shortcut(QStringLiteral("screenshot")));
    m_openFileAct->setShortcut(m_shortcuts->shortcut(QStringLiteral("open_file")));
    m_openUrlAct->setShortcut(m_shortcuts->shortcut(QStringLiteral("open_url")));
    m_togglePlaylistAct->setShortcut(m_shortcuts->shortcut(QStringLiteral("toggle_playlist")));

    auto bindExtra = [this](const QString& id, auto fn) {
        const QKeySequence seq = m_shortcuts->shortcut(id);
        if (seq.isEmpty()) {
            return;
        }
        auto* sc = new QShortcut(seq, this);
        connect(sc, &QShortcut::activated, this, fn);
        m_dynamicShortcuts.push_back(sc);
    };

    bindExtra(QStringLiteral("seek_backward_short"), [this]() {
        m_engine->seekRelative(-3.0);
        showToast(QStringLiteral("-3 s"));
    });
    bindExtra(QStringLiteral("seek_forward_short"), [this]() {
        m_engine->seekRelative(3.0);
        showToast(QStringLiteral("+3 s"));
    });
    bindExtra(QStringLiteral("seek_backward_long"), [this]() {
        m_engine->seekRelative(-30.0);
        showToast(QStringLiteral("-30 s"));
    });
    bindExtra(QStringLiteral("seek_forward_long"), [this]() {
        m_engine->seekRelative(30.0);
        showToast(QStringLiteral("+30 s"));
    });
    bindExtra(QStringLiteral("volume_up"), [this]() {
        const int v = std::min(150, m_engine->volume() + 5);
        applyVolumeChange(v);
    });
    bindExtra(QStringLiteral("volume_down"), [this]() {
        const int v = std::max(0, m_engine->volume() - 5);
        applyVolumeChange(v);
    });
    bindExtra(QStringLiteral("speed_up"), [this]() {
        const double s = std::min(4.0, m_engine->speed() + 0.25);
        m_engine->setSpeed(s);
        m_settings->setSpeed(s);
    });
    bindExtra(QStringLiteral("speed_down"), [this]() {
        const double s = std::max(0.25, m_engine->speed() - 0.25);
        m_engine->setSpeed(s);
        m_settings->setSpeed(s);
    });
    bindExtra(QStringLiteral("speed_reset"), [this]() {
        m_engine->setSpeed(1.0);
        m_settings->setSpeed(1.0);
    });
    bindExtra(QStringLiteral("sub_delay_minus"), [this]() {
        auto s = m_settings->subtitleSettings();
        s.delaySeconds -= 0.1;
        m_settings->setSubtitleSettings(s);
        m_engine->applySubtitleSettings(s);
        showToast(QStringLiteral("Sub delay: %1 s").arg(s.delaySeconds, 0, 'f', 1));
    });
    bindExtra(QStringLiteral("sub_delay_plus"), [this]() {
        auto s = m_settings->subtitleSettings();
        s.delaySeconds += 0.1;
        m_settings->setSubtitleSettings(s);
        m_engine->applySubtitleSettings(s);
        showToast(QStringLiteral("Sub delay: %1 s").arg(s.delaySeconds, 0, 'f', 1));
    });
    bindExtra(QStringLiteral("audio_delay_minus"), [this]() {
        m_audioDelaySec -= 0.05;
        m_engine->setAudioDelay(m_audioDelaySec);
        showToast(QStringLiteral("Audio delay: %1 s").arg(m_audioDelaySec, 0, 'f', 2));
    });
    bindExtra(QStringLiteral("audio_delay_plus"), [this]() {
        m_audioDelaySec += 0.05;
        m_engine->setAudioDelay(m_audioDelaySec);
        showToast(QStringLiteral("Audio delay: %1 s").arg(m_audioDelaySec, 0, 'f', 2));
    });

    // OS hardware media keys (Qt::ApplicationShortcut)
    auto bindMediaKey = [this](Qt::Key key, auto fn) {
        auto* sc =
            new QShortcut(QKeySequence(key), this, nullptr, nullptr, Qt::ApplicationShortcut);
        connect(sc, &QShortcut::activated, this, fn);
        m_dynamicShortcuts.push_back(sc);
    };
    bindMediaKey(Qt::Key_MediaTogglePlayPause, [this]() { m_engine->togglePlayPause(); });
    bindMediaKey(Qt::Key_MediaPlay, [this]() { m_engine->play(); });
    bindMediaKey(Qt::Key_MediaPause, [this]() { m_engine->pause(); });
    bindMediaKey(Qt::Key_MediaStop, [this]() { m_engine->stop(); });
    bindMediaKey(Qt::Key_MediaNext,
                 [this]() { m_playlist->nextIndex(playlist::AdvanceReason::Manual); });
    bindMediaKey(Qt::Key_MediaPrevious, [this]() { m_playlist->previousIndex(); });
}

void MainWindow::retranslateUi() {
    m_fileMenu->setTitle(m_i18n->trKey(QStringLiteral("menu.file")));
    m_recentMenu->setTitle(m_i18n->trKey(QStringLiteral("menu.recent")));
    m_playbackMenu->setTitle(m_i18n->trKey(QStringLiteral("menu.playback")));
    m_speedMenu->setTitle(m_i18n->trKey(QStringLiteral("menu.speed")));
    m_chaptersMenu->setTitle(m_i18n->trKey(QStringLiteral("menu.chapters")));
    m_audioMenu->setTitle(m_i18n->trKey(QStringLiteral("menu.audio")));
    m_audioTrackMenu->setTitle(m_i18n->trKey(QStringLiteral("menu.audio_track")));
    m_videoMenu->setTitle(m_i18n->trKey(QStringLiteral("menu.video")));
    m_aspectMenu->setTitle(m_i18n->trKey(QStringLiteral("menu.aspect")));
    m_subMenu->setTitle(m_i18n->trKey(QStringLiteral("menu.subtitles")));
    m_subTrackMenu->setTitle(m_i18n->trKey(QStringLiteral("menu.sub_track")));
    m_playlistMenu->setTitle(m_i18n->trKey(QStringLiteral("menu.playlist")));
    m_toolsMenu->setTitle(m_i18n->trKey(QStringLiteral("menu.tools")));
    m_themeMenu->setTitle(m_i18n->trKey(QStringLiteral("menu.theme")));
    m_langMenu->setTitle(m_i18n->trKey(QStringLiteral("menu.language")));
    m_helpMenu->setTitle(m_i18n->trKey(QStringLiteral("menu.help")));

    m_openFileAct->setText(m_i18n->trKey(QStringLiteral("action.open_file")));
    m_openFolderAct->setText(m_i18n->trKey(QStringLiteral("action.open_folder")));
    m_openUrlAct->setText(m_i18n->trKey(QStringLiteral("action.open_url")));
    m_youtubeSearchAct->setText(m_i18n->trKey(QStringLiteral("action.youtube_search")));
    m_remoteMediaAct->setText(m_i18n->trKey(QStringLiteral("action.remote_media")));
    m_convertAct->setText(m_i18n->trKey(QStringLiteral("action.convert")));
    m_quitAct->setText(m_i18n->trKey(QStringLiteral("action.quit")));
    m_playPauseAct->setText(m_i18n->trKey(QStringLiteral("action.play_pause")));
    m_stopAct->setText(m_i18n->trKey(QStringLiteral("action.stop")));
    m_prevAct->setText(m_i18n->trKey(QStringLiteral("action.prev")));
    m_nextAct->setText(m_i18n->trKey(QStringLiteral("action.next")));
    m_seekBackAct->setText(m_i18n->trKey(QStringLiteral("action.seek_back")));
    m_seekFwdAct->setText(m_i18n->trKey(QStringLiteral("action.seek_fwd")));
    m_muteAct->setText(m_i18n->trKey(QStringLiteral("action.mute")));
    m_eqAct->setText(m_i18n->trKey(QStringLiteral("action.equalizer")));
    m_toggleVisualizerAct->setText(m_i18n->trKey(QStringLiteral("action.toggle_visualizer")));
    m_fullscreenAct->setText(m_i18n->trKey(QStringLiteral("action.fullscreen")));
    m_onTopAct->setText(m_i18n->trKey(QStringLiteral("action.always_on_top")));
    m_miniAct->setText(m_i18n->trKey(QStringLiteral("action.mini_player")));
    m_pipAct->setText(m_i18n->trKey(QStringLiteral("action.pip")));
    m_abSetAAct->setText(m_i18n->trKey(QStringLiteral("action.ab_set_a")));
    m_abSetBAct->setText(m_i18n->trKey(QStringLiteral("action.ab_set_b")));
    m_abClearAct->setText(m_i18n->trKey(QStringLiteral("action.ab_clear")));
    m_exportClipAct->setText(m_i18n->trKey(QStringLiteral("action.export_ab_clip")));
    m_deinterlaceAct->setText(m_i18n->trKey(QStringLiteral("action.deinterlace")));
    m_videoEffectsAct->setText(m_i18n->trKey(QStringLiteral("action.video_effects")));
    m_screenshotAct->setText(m_i18n->trKey(QStringLiteral("action.screenshot")));
    m_loadSubAct->setText(m_i18n->trKey(QStringLiteral("action.load_sub")));
    m_searchSubtitlesAct->setText(m_i18n->trKey(QStringLiteral("action.search_subtitles")));
    m_subDelayDownAct->setText(m_i18n->trKey(QStringLiteral("action.subtitle_delay_down")));
    m_subDelayUpAct->setText(m_i18n->trKey(QStringLiteral("action.subtitle_delay_up")));
    m_addBookmarkAct->setText(m_i18n->trKey(QStringLiteral("action.add_bookmark")));
    m_bookmarksMenu->setTitle(m_i18n->trKey(QStringLiteral("menu.bookmarks")));
    m_sleepTimerMenu->setTitle(m_i18n->trKey(QStringLiteral("menu.sleep_timer")));
    m_subDelayResetAct->setText(m_i18n->trKey(QStringLiteral("action.reset_subtitle_delay")));
    const QStringList sleepChoices{
        QStringLiteral("sleep.15_minutes"),   QStringLiteral("sleep.30_minutes"),
        QStringLiteral("sleep.60_minutes"),   QStringLiteral("sleep.custom"),
        QStringLiteral("sleep.end_of_track"), QStringLiteral("sleep.cancel")};
    const QList<QAction*> sleepActions = m_sleepTimerMenu->actions();
    for (qsizetype i = 0; i < qMin(sleepChoices.size(), sleepActions.size()); ++i) {
        sleepActions.at(i)->setText(m_i18n->trKey(sleepChoices.at(i)));
    }
    m_subSettingsAct->setText(m_i18n->trKey(QStringLiteral("action.sub_settings")));
    m_togglePlaylistAct->setText(m_i18n->trKey(QStringLiteral("action.toggle_playlist")));
    m_loadPlaylistAct->setText(m_i18n->trKey(QStringLiteral("action.load_playlist")));
    m_savePlaylistAct->setText(m_i18n->trKey(QStringLiteral("action.save_playlist")));
    m_clearPlaylistAct->setText(m_i18n->trKey(QStringLiteral("action.clear_playlist")));
    m_libraryAct->setText(m_i18n->trKey(QStringLiteral("library.open")));
    m_castAct->setText(m_i18n->trKey(QStringLiteral("dlna.cast")));
    m_stopCastingAct->setText(m_i18n->trKey(QStringLiteral("dlna.stop_cast")));
    m_themeDarkAct->setText(m_i18n->trKey(QStringLiteral("action.theme_dark")));
    m_themeLightAct->setText(m_i18n->trKey(QStringLiteral("action.theme_light")));
    m_langPlAct->setText(m_i18n->trKey(QStringLiteral("action.lang_pl")));
    m_langEnAct->setText(m_i18n->trKey(QStringLiteral("action.lang_en")));
    m_settingsAct->setText(m_i18n->trKey(QStringLiteral("action.settings")));
    m_formatsAct->setText(m_i18n->trKey(QStringLiteral("action.formats")));
    m_checkUpdatesAct->setText(m_i18n->trKey(QStringLiteral("action.check_updates")));
    m_aboutAct->setText(m_i18n->trKey(QStringLiteral("action.about")));

    if (m_navNowPlayingBtn) {
        m_navNowPlayingBtn->setIcon(icons::make(icons::Name::Playback));
        m_navNowPlayingBtn->setText(m_i18n->trKey(QStringLiteral("nav.now_playing")));
        m_navEqBtn->setIcon(icons::make(icons::Name::Equalizer));
        m_navEqBtn->setText(m_i18n->trKey(QStringLiteral("nav.eq_dsp")));
        m_navFxBtn->setIcon(icons::make(icons::Name::Effects));
        m_navFxBtn->setText(m_i18n->trKey(QStringLiteral("nav.video_fx")));
        m_navConvertBtn->setIcon(icons::make(icons::Name::Convert));
        m_navConvertBtn->setText(m_i18n->trKey(QStringLiteral("nav.convert")));
        m_navOpenBtn->setIcon(icons::make(icons::Name::FolderOpen));
        m_navOpenBtn->setText(m_i18n->trKey(QStringLiteral("nav.open")));
        m_navSettingsBtn->setIcon(icons::make(icons::Name::Settings));
        m_navSettingsBtn->setText(m_i18n->trKey(QStringLiteral("nav.settings")));
        m_navFullscreenBtn->setToolTip(m_i18n->trKey(QStringLiteral("ctrl.fullscreen")));
        m_navMiniBtn->setToolTip(m_i18n->trKey(QStringLiteral("ctrl.mini")));
    }

    refreshHeaderQueueLabel();
    refreshUpdateButton();
    m_controlsBar->retranslate();
    m_playlistPanel->retranslate();
    rebuildTrackAndChapterMenus();
    rebuildRecentMenu();
    if (m_engine->state() == engine::PlaybackState::Stopped) {
        statusBar()->showMessage(m_i18n->trKey(QStringLiteral("status.ready")));
    }
}

void MainWindow::openSources(const QStringList& sources, OpenMode openMode,
                             ResumePolicy resumePolicy) {
    if (sources.isEmpty()) {
        return;
    }
    saveCurrentResumePosition();
    m_noResumeNextLoad = (resumePolicy == ResumePolicy::SkipResume);

    if (openMode == OpenMode::Replace) {
        m_playlist->clear();
    }
    const bool playFirst = (openMode == OpenMode::Replace) || m_playlist->currentIndex() < 0;
    m_playlist->addSources(sources, playFirst ? playlist::AddBehavior::PlayFirstAdded
                                              : playlist::AddBehavior::AppendOnly);
}

void MainWindow::onCurrentPlaylistItemChanged(int index, const playlist::MediaItem& item) {
    Q_UNUSED(index);
    if (item.source.isEmpty()) {
        const bool available = !m_engine->currentSource().isEmpty();
        m_controlsBar->setMediaAvailable(available);
        if (!available) {
            m_loopA.reset();
            m_loopB.reset();
            m_controlsBar->setAbLoopState({}, {});
        }
        return;
    }
    updateTrackPreferenceContext(item.source, true);
    m_controlsBar->setMediaAvailable(true);
    m_loopA.reset();
    m_loopB.reset();
    m_controlsBar->setAbLoopState({}, {});

    if (m_suppressNextEngineLoad) {
        m_suppressNextEngineLoad = false;
        m_framePreviewer->setSource(item.source);
        m_spectrumExtractor->clear();
        m_spectrumSource.clear();
        m_settings->addRecentFile(item.source);
        rebuildRecentMenu();
        syncNextGaplessTrack();
        return;
    }

    saveCurrentResumePosition();

    double startPos = 0.0;
    if (m_settings->resumePlaybackEnabled() && !m_noResumeNextLoad && !item.isNetworkStream) {
        startPos = m_resumeStore.savedPosition(item.source);
    }
    m_noResumeNextLoad = false;

    m_framePreviewer->setSource(item.source);
    m_spectrumExtractor->clear();
    m_spectrumSource.clear();
    m_engine->load(item.source, startPos);
    syncNextGaplessTrack();

    m_settings->addRecentFile(item.source);
    rebuildRecentMenu();

    if (startPos >= 5.0) {
        showToast(m_i18n->trKey(QStringLiteral("status.resumed"))
                      .arg(playlist::PlaylistModel::formatDuration(startPos)));
    }
}

void MainWindow::syncNextGaplessTrack() {
    if (!m_engine || !m_playlist || !m_settings->gaplessPlaybackEnabled()) {
        if (m_engine) {
            m_engine->queueNextGapless({});
        }
        return;
    }
    const int nextIdx = m_playlist->peekNextIndex(playlist::AdvanceReason::AutoEndOfFile);
    if (nextIdx < 0) {
        m_engine->queueNextGapless({});
        return;
    }
    const auto nextItem = m_playlist->model()->itemAt(nextIdx);
    if (nextItem.source.isEmpty()) {
        m_engine->queueNextGapless({});
        return;
    }
    // Skip gapless pre-queue if user has a saved mid-track resume position
    if (m_settings->resumePlaybackEnabled() && !nextItem.isNetworkStream &&
        m_resumeStore.savedPosition(nextItem.source) >= 5.0) {
        m_engine->queueNextGapless({});
        return;
    }
    m_engine->queueNextGapless(nextItem.source);
}

void MainWindow::onMediaLoaded(const QString& source) {
    updateTrackPreferenceContext(source, false);
    m_controlsBar->setMediaAvailable(!source.isEmpty());
    updateWindowTitle();
    updateViewportMode();
    applyTrackPreferences(m_engine->tracks());
}

void MainWindow::onMetadataChanged(const engine::MediaMetadata& meta) {
    updateWindowTitle();
    updateViewportMode();

    QString sub = meta.artist;
    if (!meta.album.isEmpty()) {
        sub = sub.isEmpty() ? meta.album : QStringLiteral("%1 — %2").arg(sub, meta.album);
    }
    const QString title = meta.title.isEmpty() ? m_playlist->currentItem().title : meta.title;
    m_visualizer->setPlaybackInfo(title, sub, m_engine->position(),
                                  m_engine->state() == engine::PlaybackState::Playing);

    if (meta.hasVideo || meta.hasAudio) {
        QStringList parts;
        if (!meta.videoCodec.isEmpty()) {
            parts
                << QStringLiteral("%1 %2x%3").arg(meta.videoCodec).arg(meta.width).arg(meta.height);
        }
        if (!meta.audioCodec.isEmpty()) {
            parts << meta.audioCodec;
        }
        if (!meta.hwDecCurrent.isEmpty() && meta.hwDecCurrent != QStringLiteral("no")) {
            parts << QStringLiteral("HW: %1").arg(meta.hwDecCurrent);
        }
        m_controlsBar->setMediaInfo(title, parts.join(QStringLiteral(" · ")));
        statusBar()->showMessage(parts.join(QStringLiteral("  |  ")));
    } else {
        m_controlsBar->setMediaInfo(title);
    }
    refreshDspBadges();
    syncMediaSession();
}

void MainWindow::onTracksChanged(const QList<engine::TrackInfo>& tracks) {
    updateTrackPreferenceContext(m_engine->currentSource(), false);
    rebuildTrackAndChapterMenus();
    applyTrackPreferences(tracks);
}

void MainWindow::onChaptersChanged(const QList<engine::ChapterInfo>& chapters) {
    m_controlsBar->seekSlider()->setChapters(chapters);
    rebuildTrackAndChapterMenus();
}

void MainWindow::rebuildTrackAndChapterMenus() {
    m_audioTrackMenu->clear();
    m_subTrackMenu->clear();
    m_chaptersMenu->clear();

    QAction* audioOff =
        m_audioTrackMenu->addAction(m_i18n->trKey(QStringLiteral("action.audio_off")));
    connect(audioOff, &QAction::triggered, this, [this]() {
        saveTrackPreference(engine::TrackType::Audio, 0);
        m_engine->setAudioTrack(0);
    });

    QAction* subOff = m_subTrackMenu->addAction(m_i18n->trKey(QStringLiteral("action.sub_off")));
    connect(subOff, &QAction::triggered, this, [this]() {
        saveTrackPreference(engine::TrackType::Subtitle, 0);
        m_engine->setSubtitleTrack(0);
    });

    for (const auto& t : m_engine->tracks()) {
        const QString label =
            t.codec.isEmpty() ? t.title : QStringLiteral("%1 [%2]").arg(t.title, t.codec);
        switch (t.type) {
        case engine::TrackType::Audio: {
            QAction* act = m_audioTrackMenu->addAction(label);
            act->setCheckable(true);
            act->setChecked(t.selected);
            connect(act, &QAction::triggered, this, [this, id = t.id]() {
                saveTrackPreference(engine::TrackType::Audio, id);
                m_engine->setAudioTrack(id);
            });
            break;
        }
        case engine::TrackType::Subtitle: {
            QAction* act = m_subTrackMenu->addAction(label);
            act->setCheckable(true);
            act->setChecked(t.selected);
            connect(act, &QAction::triggered, this, [this, id = t.id]() {
                saveTrackPreference(engine::TrackType::Subtitle, id);
                m_engine->setSubtitleTrack(id);
            });
            break;
        }

        case engine::TrackType::Video:
        case engine::TrackType::Unknown:
            break;
        }
    }

    const auto chapters = m_engine->chapters();
    if (chapters.isEmpty()) {
        QAction* empty =
            m_chaptersMenu->addAction(m_i18n->trKey(QStringLiteral("status.empty_chapters")));
        empty->setEnabled(false);
    } else {
        for (const auto& ch : chapters) {
            const QString tStr = playlist::PlaylistModel::formatDuration(ch.timeSeconds);
            QAction* act = m_chaptersMenu->addAction(QStringLiteral("%1 (%2)").arg(
                ch.title, tStr.isEmpty() ? QStringLiteral("00:00") : tStr));
            connect(act, &QAction::triggered, this,
                    [this, idx = ch.index]() { m_engine->setChapter(idx); });
        }
    }
}

void MainWindow::updateTrackPreferenceContext(const QString& source, bool reset) {
    const QString folder = trackPreferenceFolderForSource(source);
    if (reset || folder != m_trackPreferenceFolder) {
        m_trackPreferenceFolder = folder;
        m_audioTrackPreferenceApplied = false;
        m_subtitleTrackPreferenceApplied = false;
    }
}

void MainWindow::applyTrackPreferences(const QList<engine::TrackInfo>& tracks) {
    if (!m_settings->rememberTrackPreferencesEnabled() || m_trackPreferenceFolder.isEmpty()) {
        return;
    }

    const settings::MediaTrackPreferences preferences =
        m_settings->trackPreferencesForFolder(m_trackPreferenceFolder);
    const auto hasTrackType = [&tracks](engine::TrackType type) {
        return std::any_of(tracks.cbegin(), tracks.cend(),
                           [type](const engine::TrackInfo& track) { return track.type == type; });
    };
    const auto hasSelectedTrack = [&tracks](engine::TrackType type) {
        return std::any_of(tracks.cbegin(), tracks.cend(), [type](const engine::TrackInfo& track) {
            return track.type == type && track.selected;
        });
    };

    if (!m_audioTrackPreferenceApplied && preferences.audio.configured &&
        hasTrackType(engine::TrackType::Audio)) {
        if (preferences.audio.disabled) {
            m_audioTrackPreferenceApplied = true;
            if (hasSelectedTrack(engine::TrackType::Audio)) {
                m_engine->setAudioTrack(0);
            }
        } else if (const auto* track =
                       findPreferredTrack(preferences.audio, engine::TrackType::Audio, tracks)) {
            m_audioTrackPreferenceApplied = true;
            if (!track->selected) {
                m_engine->setAudioTrack(track->id);
            }
        }
    }

    if (!m_subtitleTrackPreferenceApplied && preferences.subtitle.configured &&
        hasTrackType(engine::TrackType::Subtitle)) {
        if (preferences.subtitle.disabled) {
            m_subtitleTrackPreferenceApplied = true;
            if (hasSelectedTrack(engine::TrackType::Subtitle)) {
                m_engine->setSubtitleTrack(0);
            }
        } else if (const auto* track = findPreferredTrack(preferences.subtitle,
                                                          engine::TrackType::Subtitle, tracks)) {
            m_subtitleTrackPreferenceApplied = true;
            if (!track->selected) {
                m_engine->setSubtitleTrack(track->id);
            }
        }
    }
}

void MainWindow::saveTrackPreference(engine::TrackType type, int trackId) {
    if (!m_settings->rememberTrackPreferencesEnabled()) {
        return;
    }

    updateTrackPreferenceContext(m_engine->currentSource(), false);
    if (m_trackPreferenceFolder.isEmpty()) {
        return;
    }

    settings::MediaTrackPreferences preferences =
        m_settings->trackPreferencesForFolder(m_trackPreferenceFolder);
    settings::TrackPreferenceSelection selection;
    if (trackId <= 0) {
        selection = disabledTrackPreference();
    } else {
        const QList<engine::TrackInfo> tracks = m_engine->tracks();
        const auto track = std::find_if(
            tracks.cbegin(), tracks.cend(), [type, trackId](const engine::TrackInfo& candidate) {
                return candidate.type == type && candidate.id == trackId;
            });
        if (track == tracks.cend()) {
            return;
        }
        selection = makeTrackPreference(*track, tracks);
    }

    if (type == engine::TrackType::Audio) {
        preferences.audio = selection;
        m_audioTrackPreferenceApplied = true;
    } else if (type == engine::TrackType::Subtitle) {
        preferences.subtitle = selection;
        m_subtitleTrackPreferenceApplied = true;
    } else {
        return;
    }
    m_settings->setTrackPreferencesForFolder(m_trackPreferenceFolder, preferences);
}

void MainWindow::rebuildRecentMenu() {
    m_recentMenu->clear();
    const QStringList recent = m_settings->recentFiles();
    for (const QString& src : recent) {
        QAction* act = m_recentMenu->addAction(src);
        connect(act, &QAction::triggered, this,
                [this, src]() { openSources({src}, OpenMode::Replace); });
    }
    if (!recent.isEmpty()) {
        m_recentMenu->addSeparator();
        QAction* clearAct =
            m_recentMenu->addAction(m_i18n->trKey(QStringLiteral("action.clear_recent")));
        connect(clearAct, &QAction::triggered, this, [this]() {
            m_settings->clearRecentFiles();
            rebuildRecentMenu();
        });
    }
}

void MainWindow::onEndOfFileReached(engine::EndOfFileStatus status) {
    saveCurrentResumePosition();
    if (m_sleepAtEndOfTrack && status == engine::EndOfFileStatus::Completed) {
        m_sleepAtEndOfTrack = false;
        m_sleepTimer.stop();
        m_engine->stop();
        showToast(m_i18n->trKey(QStringLiteral("sleep.timer_finished")));
        return;
    }
    if (status == engine::EndOfFileStatus::Completed) {
        m_playlist->nextIndex(playlist::AdvanceReason::AutoEndOfFile);
    }
}

void MainWindow::onEngineError(const QString& msg) {
    showToast(m_i18n->trKey(QStringLiteral("status.error")).arg(msg), ToastLevel::Error);
    statusBar()->showMessage(msg);
}

void MainWindow::onOpenFiles() {
    QStringList patterns;
    for (const QString& ext : playlist::PlaylistManager::supportedMediaExtensions()) {
        patterns << QStringLiteral("*.%1").arg(ext);
    }
    patterns << QStringLiteral("*.m3u") << QStringLiteral("*.m3u8") << QStringLiteral("*.pls")
             << QStringLiteral("*.xspf") << QStringLiteral("*.cue") << QStringLiteral("*.asx")
             << QStringLiteral("*.wpl");
    const QString filter = QStringLiteral("All Media & Playlists (%1);;All Files (*)")
                               .arg(patterns.join(QLatin1Char(' ')));
    const QStringList files = QFileDialog::getOpenFileNames(this, QString(), QString(), filter);
    if (!files.isEmpty()) {
        openSources(files, OpenMode::Replace);
    }
}

void MainWindow::onOpenFolder() {
    const QString dir = QFileDialog::getExistingDirectory(this);
    if (!dir.isEmpty()) {
        openSources({dir}, OpenMode::Replace);
    }
}

void MainWindow::onShowLibrary() {
    LibraryDialog dialog(m_settings->libraryFolders(),
                         playlist::PlaylistManager::supportedMediaExtensions(), m_i18n, this);
    connect(&dialog, &LibraryDialog::playRequested, this, [this](const QString& path) {
        m_playlist->addSources({path}, playlist::AddBehavior::PlayFirstAdded);
    });
    dialog.exec();
    m_settings->setLibraryFolders(dialog.folders());
    m_settings->sync();
}

void MainWindow::onOpenUrl() {
    OpenUrlDialog dlg(m_settings->ytDlpMaxHeight(), m_i18n, this);
    if (dlg.exec() == QDialog::Accepted && !dlg.url().isEmpty()) {
        m_settings->setYtDlpMaxHeight(dlg.maxHeight());
        m_engine->setYtDlpMaxHeight(dlg.maxHeight());
        openSources({dlg.url()}, dlg.enqueue() ? OpenMode::Enqueue : OpenMode::Replace);
    }
}

void MainWindow::onOpenRemoteMedia() {
    RemoteMediaDialog dialog(m_settings, m_i18n, this);
    connect(&dialog, &RemoteMediaDialog::mediaRequested, this,
            [this](const QString& source, const QString& title, bool enqueue) {
                const playlist::MediaItem item = playlist::MediaItem::fromSource(source, title);
                m_playlist->addMediaItems({item}, enqueue ? playlist::AddBehavior::AppendOnly
                                                          : playlist::AddBehavior::PlayFirstAdded);
            });
    dialog.exec();
}

void MainWindow::onSearchYouTube() {
    YouTubeSearchDialog dialog(m_settings->ytDlpMaxHeight(), m_i18n, this);
    connect(&dialog, &YouTubeSearchDialog::mediaRequested, this,
            [this](const QString& source, const QString& title, bool enqueue, int maxHeight) {
                m_settings->setYtDlpMaxHeight(maxHeight);
                m_engine->setYtDlpMaxHeight(maxHeight);
                const playlist::MediaItem item = playlist::MediaItem::fromSource(source, title);
                m_playlist->addMediaItems({item}, enqueue ? playlist::AddBehavior::AppendOnly
                                                          : playlist::AddBehavior::PlayFirstAdded);
            });
    dialog.exec();
}

void MainWindow::onLoadSubtitleFile() {
    const QString filter = QStringLiteral(
        "Subtitles (*.srt *.ass *.ssa *.vtt *.sub *.idx *.sup *.smi *.sami *.rt *.lrc "
        "*.ttml *.dfxp *.usf *.jss *.mpl2 *.pjs);;All Files (*)");
    const QString file = QFileDialog::getOpenFileName(this, QString(), QString(), filter);
    if (!file.isEmpty()) {
        m_engine->addExternalSubtitle(file);
    }
}

void MainWindow::onSearchSubtitles() {
    QString query = m_engine->metadata().title.trimmed();
    if (query.isEmpty()) {
        query = QFileInfo(m_engine->currentSource()).completeBaseName();
    }
    if (query.isEmpty()) {
        showToast(m_i18n->trKey(QStringLiteral("subtitle.search_no_media")));
        return;
    }
    const QByteArray encodedQuery = QUrl::toPercentEncoding(query);
    const QUrl searchUrl(QStringLiteral("https://www.opensubtitles.com/en/search-all?query=%1")
                             .arg(QString::fromLatin1(encodedQuery)));
    if (!QDesktopServices::openUrl(searchUrl)) {
        showToast(m_i18n->trKey(QStringLiteral("subtitle.search_failed")), ToastLevel::Error);
    }
}

void MainWindow::onCastToDlna() {
    DlnaCastDialog dialog(m_dlnaCastController, m_engine->currentSource(), m_i18n, this);
    dialog.exec();
}

void MainWindow::onAddBookmark() {
    const QString source = m_engine->currentSource();
    if (source.isEmpty()) {
        showToast(m_i18n->trKey(QStringLiteral("bookmark.no_media")));
        return;
    }
    const QString position = playlist::PlaylistModel::formatDuration(m_engine->position());
    const QString defaultLabel =
        m_i18n->trKey(QStringLiteral("bookmark.default_label")).arg(position);
    bool accepted = false;
    const QString label =
        QInputDialog::getText(this, m_i18n->trKey(QStringLiteral("menu.bookmarks")),
                              m_i18n->trKey(QStringLiteral("bookmark.label_prompt")),
                              QLineEdit::Normal, defaultLabel, &accepted);
    if (!accepted || label.trimmed().isEmpty()) {
        return;
    }
    m_settings->addPlaybackBookmark(source, {m_engine->position(), label});
    m_settings->sync();
    showToast(m_i18n->trKey(QStringLiteral("bookmark.saved")));
}

void MainWindow::onQuickBookmark() {
    const QString source = m_engine->currentSource();
    if (source.isEmpty()) {
        showToast(m_i18n->trKey(QStringLiteral("bookmark.no_media")));
        return;
    }

    const double position = m_engine->position();
    const QString label = m_i18n->trKey(QStringLiteral("bookmark.default_label"))
                              .arg(playlist::PlaylistModel::formatDuration(position));
    m_settings->addPlaybackBookmark(source, {position, label});
    m_settings->sync();
    showToast(m_i18n->trKey(QStringLiteral("bookmark.saved")));
}

void MainWindow::onAdjustSubtitleDelay(const double deltaSeconds) {
    engine::SubtitleSettings settings = m_settings->subtitleSettings();
    settings.delaySeconds = std::clamp(settings.delaySeconds + deltaSeconds, -30.0, 30.0);
    m_settings->setSubtitleSettings(settings);
    m_engine->applySubtitleSettings(settings);
    showToast(
        m_i18n->trKey(QStringLiteral("subtitle.delay_set")).arg(settings.delaySeconds, 0, 'f', 1));
}

void MainWindow::rebuildBookmarksMenu() {
    m_bookmarksMenu->clear();
    const QString source = m_engine->currentSource();
    const QList<settings::PlaybackBookmark> bookmarks = source.isEmpty()
                                                            ? QList<settings::PlaybackBookmark>{}
                                                            : m_settings->playbackBookmarks(source);
    if (bookmarks.isEmpty()) {
        QAction* emptyAction =
            m_bookmarksMenu->addAction(m_i18n->trKey(QStringLiteral("bookmark.empty")));
        emptyAction->setEnabled(false);
    } else {
        for (const settings::PlaybackBookmark& bookmark : bookmarks) {
            const QString text = QStringLiteral("%1 — %2").arg(
                bookmark.label, playlist::PlaylistModel::formatDuration(bookmark.positionSeconds));
            QAction* action = m_bookmarksMenu->addAction(text);
            connect(action, &QAction::triggered, this,
                    [this, bookmark]() { m_engine->seekAbsolute(bookmark.positionSeconds); });
        }
        m_bookmarksMenu->addSeparator();
        QAction* clearAction =
            m_bookmarksMenu->addAction(m_i18n->trKey(QStringLiteral("bookmark.clear")));
        connect(clearAction, &QAction::triggered, this, [this, source]() {
            m_settings->clearPlaybackBookmarks(source);
            m_settings->sync();
            rebuildBookmarksMenu();
        });
    }
}

void MainWindow::onLoadPlaylist() {
    const QString filter = QStringLiteral(
        "Playlists (*.m3u *.m3u8 *.pls *.xspf *.cue *.asx *.wax *.wvx *.wpl);;All Files (*)");
    const QString file = QFileDialog::getOpenFileName(this, QString(), QString(), filter);
    if (!file.isEmpty()) {
        const playlist::PlaylistWriteResult res =
            m_playlist->loadPlaylistFile(file, playlist::LoadMode::Replace);
        if (!res.ok) {
            showToast(res.error.isEmpty() ? QStringLiteral("Failed to load playlist.") : res.error,
                      ToastLevel::Error);
        } else if (m_playlist->count() > 0) {
            m_playlist->selectIndex(0);
        }
    }
}

void MainWindow::onSavePlaylist() {
    const bool containsCredentials =
        std::any_of(m_playlist->model()->items().cbegin(), m_playlist->model()->items().cend(),
                    [](const playlist::MediaItem& item) {
                        return app::sourceContainsCredentials(item.source);
                    });
    if (containsCredentials) {
        showToast(m_i18n->trKey(QStringLiteral("remote.credentials_playlist_blocked")),
                  ToastLevel::Error);
        return;
    }

    const QString filter = QStringLiteral("M3U8 Playlist (*.m3u8);;M3U Playlist (*.m3u);;PLS "
                                          "Playlist (*.pls);;XSPF Playlist (*.xspf)");
    const QString file =
        QFileDialog::getSaveFileName(this, QString(), QStringLiteral("playlist.m3u8"), filter);
    if (!file.isEmpty()) {
        const playlist::PlaylistWriteResult res = m_playlist->savePlaylistFile(file);
        if (!res.ok) {
            showToast(res.error, ToastLevel::Error);
        }
    }
}

void MainWindow::onTakeScreenshot() {
    const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"));
    const QString outPath = QDir(m_settings->screenshotDirectory())
                                .filePath(QStringLiteral("MeMiPlayer_%1.png").arg(stamp));
    m_engine->captureScreenshot(outPath);
}

void MainWindow::onToggleFullscreen() {
    if (m_isMiniPlayer) {
        onToggleMiniPlayer();
    }
    if (m_isPipMode) {
        onTogglePictureInPicture();
    }
    m_isFullscreen = !m_isFullscreen;
    m_fullscreenAct->setChecked(m_isFullscreen);
    if (m_isFullscreen) {
        menuBar()->hide();
        statusBar()->hide();
        if (m_topHeaderCard) {
            m_topHeaderCard->hide();
        }
        m_playlistPanel->hide();
        showFullScreen();
        applyLayoutMode();
        m_fullscreenHideTimer.start();
    } else {
        m_fullscreenHideTimer.stop();
        m_videoWidget->unsetCursor();
        showNormal();
        menuBar()->show();
        statusBar()->show();
        if (m_topHeaderCard) {
            m_topHeaderCard->show();
        }
        m_controlsBar->show();
        m_playlistPanel->setVisible(m_settings->playlistVisible());
        applyLayoutMode();
    }
}

void MainWindow::setWindowOnTopFlag(bool onTop) {
    m_isAlwaysOnTop = onTop;
    m_onTopAct->setChecked(onTop);
    m_controlsBar->setAlwaysOnTop(onTop);
    setWindowFlag(Qt::WindowStaysOnTopHint, onTop);
    show();
}

void MainWindow::onToggleAlwaysOnTop() {
    setWindowOnTopFlag(!m_isAlwaysOnTop);
}

void MainWindow::onToggleMiniPlayer() {
    if (m_isFullscreen) {
        onToggleFullscreen();
    }
    if (m_isPipMode) {
        onTogglePictureInPicture();
    }
    m_isMiniPlayer = !m_isMiniPlayer;
    m_miniAct->setChecked(m_isMiniPlayer);
    if (m_navMiniBtn) {
        m_navMiniBtn->setChecked(m_isMiniPlayer);
    }
    m_controlsBar->setMiniMode(m_isMiniPlayer);

    if (m_isMiniPlayer) {
        m_preMiniGeometry = saveGeometry();
        m_preMiniPlaylistVisible = m_playlistPanel->isVisible();
        menuBar()->hide();
        statusBar()->hide();
        if (m_topHeaderCard) {
            m_topHeaderCard->hide();
        }
        m_playlistPanel->hide();
        setMinimumSize(360, 240);
        resize(460, 290);
        setWindowOnTopFlag(true);
        applyLayoutMode();
    } else {
        menuBar()->show();
        statusBar()->show();
        if (m_topHeaderCard) {
            m_topHeaderCard->show();
        }
        m_playlistPanel->setVisible(m_preMiniPlaylistVisible);
        setWindowOnTopFlag(false);
        if (!m_preMiniGeometry.isEmpty()) {
            restoreGeometry(m_preMiniGeometry);
        }
        applyLayoutMode();
    }
}

void MainWindow::onTogglePictureInPicture() {
    if (m_isFullscreen) {
        onToggleFullscreen();
    }
    if (m_isMiniPlayer) {
        onToggleMiniPlayer();
    }
    m_isPipMode = !m_isPipMode;
    m_pipAct->setChecked(m_isPipMode);
    m_controlsBar->setPipMode(m_isPipMode);
    m_videoWidget->setDragMoveEnabled(m_isPipMode);

    if (m_isPipMode) {
        m_prePipGeometry = saveGeometry();
        m_prePipPlaylistVisible = m_playlistPanel->isVisible();
        menuBar()->hide();
        statusBar()->hide();
        if (m_topHeaderCard) {
            m_topHeaderCard->hide();
        }
        m_playlistPanel->hide();
        m_controlsBar->hide();
        setWindowFlags(windowFlags() | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
        setMinimumSize(280, 158);
        resize(400, 225);
        if (QScreen* scr = screen() ? screen() : QGuiApplication::primaryScreen()) {
            const QRect avail = scr->availableGeometry();
            move(avail.right() - width() - 20, avail.bottom() - height() - 20);
        }
        show();
        applyLayoutMode();
        showToast(m_i18n->trKey(QStringLiteral("status.pip_hint")));
    } else {
        setWindowFlags(windowFlags() & ~(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint));
        m_isAlwaysOnTop = false;
        m_onTopAct->setChecked(false);
        m_controlsBar->setAlwaysOnTop(false);
        menuBar()->show();
        statusBar()->show();
        if (m_topHeaderCard) {
            m_topHeaderCard->show();
        }
        m_controlsBar->show();
        m_playlistPanel->setVisible(m_prePipPlaylistVisible);
        setMinimumSize(0, 0);
        show();
        if (!m_prePipGeometry.isEmpty()) {
            restoreGeometry(m_prePipGeometry);
        }
        applyLayoutMode();
    }
}

void MainWindow::onSetLoopA() {
    if (m_engine->currentSource().isEmpty()) {
        showToast(m_i18n->trKey(QStringLiteral("bookmark.no_media")));
        return;
    }

    m_loopA = m_engine->position();
    m_loopB.reset();
    const QString aStr = playlist::PlaylistModel::formatDuration(*m_loopA);
    const QString msg = m_i18n->trKey(QStringLiteral("status.ab_set_a")).arg(aStr);
    m_controlsBar->setAbLoopState(m_loopA, m_loopB);
    showToast(msg);
}

void MainWindow::onSetLoopB() {
    if (m_engine->currentSource().isEmpty()) {
        showToast(m_i18n->trKey(QStringLiteral("bookmark.no_media")));
        return;
    }
    if (!m_loopA) {
        showToast(m_i18n->trKey(QStringLiteral("status.ab_set_a_first")));
        return;
    }

    const double pos = m_engine->position();
    if (pos <= *m_loopA + 0.1) {
        showToast(m_i18n->trKey(QStringLiteral("status.ab_set_b_after_a")));
        return;
    }
    m_loopB = pos;
    const QString aStr = playlist::PlaylistModel::formatDuration(*m_loopA);
    const QString bStr = playlist::PlaylistModel::formatDuration(*m_loopB);
    const QString msg = m_i18n->trKey(QStringLiteral("status.ab_loop_active")).arg(aStr, bStr);
    m_controlsBar->setAbLoopState(m_loopA, m_loopB);
    showToast(msg);
    m_engine->seekAbsolute(*m_loopA);
}

void MainWindow::onClearAbLoop() {
    m_loopA.reset();
    m_loopB.reset();
    m_controlsBar->setAbLoopState({}, {});
    showToast(m_i18n->trKey(QStringLiteral("status.ab_cleared")));
}

void MainWindow::onExportAbClip() {
    const double startSec = m_loopA.value_or(-1.0);
    const double endSec = m_loopB.value_or(-1.0);
    ConvertDialog dlg(m_engine->currentSource(), m_engine->duration(), m_i18n, this, startSec,
                      endSec);
    dlg.exec();
}

void MainWindow::onTogglePlaylist() {
    const bool next = !m_playlistPanel->isVisible();
    m_playlistPanel->setVisible(next);
    m_togglePlaylistAct->setChecked(next);
    m_controlsBar->setPlaylistVisible(next);
    if (m_navQueueBtn) {
        m_navQueueBtn->setChecked(next);
    }
    m_settings->setPlaylistVisible(next);
}

void MainWindow::onToggleVisualizer() {
    m_forceVisualizer = m_toggleVisualizerAct->isChecked();
    updateViewportMode();
}

void MainWindow::updateViewportMode() {
    const auto meta = m_engine->metadata();
    const bool showVis = m_forceVisualizer ||
                         (m_settings->audioVisualizerEnabled() && !meta.hasVideo && meta.hasAudio);
    m_viewportStack->setCurrentIndex(showVis ? 1 : 0);

    const QString src = m_engine->currentSource();
    if (showVis && !src.isEmpty() && m_spectrumSource != src) {
        m_spectrumSource = src;
        m_spectrumExtractor->loadSource(src);
    }
}

void MainWindow::onShowEqualizer() {
    EqualizerDialog dlg(m_settings->audioEqualizer(), m_i18n, this);
    connect(&dlg, &EqualizerDialog::settingsChanged, this,
            [this](const engine::AudioEqualizerSettings& s) {
                m_engine->applyAudioEqualizer(s);
                m_settings->setAudioEqualizer(s);
                refreshDspBadges();
            });
    dlg.exec();
    refreshDspBadges();
    syncMediaSession();
}

void MainWindow::onShowVideoEffects() {
    VideoEffectsDialog dlg(m_settings->videoFilters(), m_i18n, this);
    connect(&dlg, &VideoEffectsDialog::filtersChanged, this,
            [this](const engine::VideoFilterSettings& f) {
                m_engine->applyVideoFilters(f);
                m_settings->setVideoFilters(f);
                m_deinterlaceAct->setChecked(f.deinterlace);
            });
    dlg.exec();
}

void MainWindow::onShowSubtitleSettings() {
    SubtitleSettingsDialog dlg(m_settings->subtitleSettings(), m_audioDelaySec, m_i18n, this);
    connect(&dlg, &SubtitleSettingsDialog::subtitleSettingsChanged, this,
            [this](const engine::SubtitleSettings& s) {
                m_engine->applySubtitleSettings(s);
                m_settings->setSubtitleSettings(s);
            });
    connect(&dlg, &SubtitleSettingsDialog::audioDelayChanged, this, [this](double sec) {
        m_audioDelaySec = sec;
        m_engine->setAudioDelay(sec);
    });
    dlg.exec();
}

void MainWindow::onShowConvertDialog() {
    ConvertDialog dlg(m_engine->currentSource(), m_engine->duration(), m_i18n, this);
    dlg.exec();
}

void MainWindow::openSettingsAtTab(int tabIndex) {
    if (!m_settingsPage) {
        m_settingsPage =
            new SettingsDialog(m_settings, m_shortcuts, m_i18n, m_mainPageStack, m_updater);
        m_settingsPage->setWindowFlags(Qt::Widget);
        m_settingsPage->setModal(false);
        m_mainPageStack->addWidget(m_settingsPage);

        connect(m_settingsPage, &SettingsDialog::formatsRequested, this,
                &MainWindow::onShowFormats);
        connect(m_settingsPage, &SettingsDialog::settingsApplied, this, [this]() {
            m_i18n->setLanguage(m_settings->language());
            settings::ThemeManager::applyTheme(*qApp, m_settings->themePreset());
            m_engine->setHwAccelMode(m_settings->hwAccelMode());
            m_engine->setGaplessEnabled(m_settings->gaplessPlaybackEnabled());
            m_audioTrackPreferenceApplied = false;
            m_subtitleTrackPreferenceApplied = false;
            updateTrackPreferenceContext(m_engine->currentSource(), false);
            applyTrackPreferences(m_engine->tracks());
            refreshBranding();
            refreshDspBadges();
            applyLayoutMode();
            syncNextGaplessTrack();
            updateViewportMode();
        });
        connect(m_settingsPage, &QDialog::finished, this, [this]() {
            m_mainPageStack->setCurrentWidget(m_playerPage);
            m_navSettingsBtn->setChecked(false);
            if (m_settingsPage) {
                m_mainPageStack->removeWidget(m_settingsPage);
                m_settingsPage->deleteLater();
                m_settingsPage = nullptr;
            }
            refreshUpdateButton();
        });
    }

    m_settingsPage->setCurrentTab(tabIndex);
    m_mainPageStack->setCurrentWidget(m_settingsPage);
    m_navSettingsBtn->setChecked(true);
}

void MainWindow::refreshBranding() {
    const QString iconRes = settings::AppSettings::iconResourcePath(m_settings->iconStyle());
    setWindowIcon(QIcon(iconRes));
    if (m_brandIconLbl) {
        m_brandIconLbl->setPixmap(QIcon(iconRes).pixmap(30, 30));
    }
    if (m_updater && m_versionBadge && m_devBadge) {
        const auto build = m_updater->buildInfo();
        m_versionBadge->setText(QStringLiteral("v%1").arg(build.version));
        m_devBadge->setVisible(build.channel == settings::UpdateChannel::Dev);
    }
}

void MainWindow::refreshDspBadges() {
    const auto eq = m_settings->audioEqualizer();
    const bool normActive = (eq.normMode != engine::AudioNormMode::Off) ||
                            (eq.replayGain != engine::ReplayGainMode::Off);
    const QString hwCur = m_engine->metadata().hwDecCurrent;
    QString hwLabel = QStringLiteral("Auto");
    if (!hwCur.isEmpty() && hwCur != QStringLiteral("no")) {
        hwLabel = hwCur;
    } else if (m_settings->hwAccelMode() == engine::HwAccelMode::Disabled) {
        hwLabel = QStringLiteral("SW");
    }
    m_controlsBar->setDspStatus(eq.enabled, eq.compressorEnabled, normActive, hwLabel);
    if (m_navEqBtn) {
        m_navEqBtn->setChecked(eq.enabled || eq.compressorEnabled || normActive);
    }
}

void MainWindow::refreshHeaderQueueLabel() {
    if (!m_navQueueBtn) {
        return;
    }
    const int n = m_playlist ? m_playlist->count() : 0;
    m_navQueueBtn->setIcon(icons::make(icons::Name::Queue));
    m_navQueueBtn->setText(
        QStringLiteral("%1 (%2)").arg(m_i18n->trKey(QStringLiteral("nav.queue"))).arg(n));
}

void MainWindow::applyLayoutMode() {
    if (!m_centralLayout) {
        return;
    }
    if (m_isFullscreen || m_isMiniPlayer || m_isPipMode) {
        m_centralLayout->setContentsMargins(0, 0, 0, 0);
        return;
    }
    if (m_settings->layoutMode() == settings::UiLayoutMode::Centered && width() > 960) {
        const int pad = std::clamp((width() - 940) / 2, 12, 260);
        m_centralLayout->setContentsMargins(pad, 8, pad, 10);
    } else {
        m_centralLayout->setContentsMargins(12, 8, 12, 10);
    }
}

void MainWindow::syncMediaSession() {
    if (!m_mediaSession) {
        return;
    }
    const auto meta = m_engine->metadata();
    const auto item = m_playlist->currentItem();

    platform::MediaSessionState s;
    s.playbackState = m_engine->state();
    s.title = !meta.title.isEmpty() ? meta.title : item.title;
    s.artist = meta.artist;
    s.album = meta.album;
    s.positionSeconds = m_engine->position();
    s.durationSeconds = m_engine->duration();
    s.rate = m_engine->speed();
    s.volume = m_engine->isMuted() ? 0.0 : static_cast<double>(m_engine->volume()) / 100.0;
    s.shuffle = m_playlist->isShuffleEnabled();
    s.repeatMode = m_playlist->repeatMode();
    s.canPlay = (m_playlist->count() > 0 || !m_engine->currentSource().isEmpty());
    s.canPause = s.canPlay;
    s.canGoNext = (m_playlist->count() > 0);
    s.canGoPrevious = (m_playlist->count() > 0);
    s.canSeek = (meta.isSeekable && s.durationSeconds > 0.0);
    m_mediaSession->updateState(s);
}

void MainWindow::onShowSettings() {
    openSettingsAtTab(SettingsDialog::GeneralSection);
}

void MainWindow::onShowUpdates() {
    openSettingsAtTab(SettingsDialog::UpdatesSection);
    if (!m_updater->isChecking() && !m_updater->isInstalling()) {
        m_updater->checkForUpdates(false);
    }
}

void MainWindow::refreshUpdateButton() {
    if (!m_updateBtn || !m_updater) {
        return;
    }
    QString stateProp = QStringLiteral("idle");
    icons::Name icon = icons::Name::Refresh;
    QString tooltip = m_i18n->trKey(QStringLiteral("updates.btn_tooltip_idle"));

    if (m_updater->isInstalledReady()) {
        stateProp = QStringLiteral("ready");
        icon = icons::Name::Check;
        tooltip = m_i18n->trKey(QStringLiteral("updates.btn_tooltip_ready"));
    } else if (m_updater->hasActionableUpdate()) {
        stateProp = QStringLiteral("available");
        icon = icons::Name::Download;
        const auto info = m_updater->latestInfo();
        const QString ver = info ? info->latestVersion : QString();
        tooltip = m_i18n->trKey(QStringLiteral("updates.btn_tooltip_available")).arg(ver);
    }

    m_updateBtn->setIcon(icons::make(icon));
    m_updateBtn->setIconSize(QSize(18, 18));
    m_updateBtn->setToolTip(tooltip);
    if (m_updateBtn->property("updateState").toString() != stateProp) {
        m_updateBtn->setProperty("updateState", stateProp);
        m_updateBtn->style()->unpolish(m_updateBtn);
        m_updateBtn->style()->polish(m_updateBtn);
    }
}

void MainWindow::onShowFormats() {
    FormatsDialog dlg(m_engine, m_i18n, this);
    dlg.exec();
}

void MainWindow::onShowAbout() {
    AboutDialog dlg(m_i18n, this, settings::AppSettings::iconResourcePath(m_settings->iconStyle()));
    dlg.exec();
}

void MainWindow::onContextMenuRequested(const QPoint& globalPos) {
    QMenu menu(this);
    menu.addAction(m_playPauseAct);
    menu.addAction(m_stopAct);
    menu.addAction(m_prevAct);
    menu.addAction(m_nextAct);
    menu.addSeparator();
    menu.addAction(m_openFileAct);
    menu.addAction(m_openUrlAct);
    menu.addSeparator();
    menu.addMenu(m_audioTrackMenu);
    menu.addMenu(m_subTrackMenu);
    menu.addMenu(m_chaptersMenu);
    menu.addMenu(m_aspectMenu);
    menu.addSeparator();
    menu.addAction(m_eqAct);
    menu.addAction(m_videoEffectsAct);
    menu.addAction(m_subSettingsAct);
    menu.addAction(m_abSetAAct);
    menu.addAction(m_abSetBAct);
    menu.addAction(m_abClearAct);
    menu.addAction(m_exportClipAct);
    menu.addAction(m_convertAct);
    menu.addAction(m_screenshotAct);
    menu.addSeparator();
    menu.addAction(m_fullscreenAct);
    menu.addAction(m_miniAct);
    menu.addAction(m_pipAct);
    menu.addAction(m_onTopAct);
    menu.addAction(m_togglePlaylistAct);
    menu.exec(globalPos);
}

void MainWindow::updateWindowTitle() {
    const auto meta = m_engine->metadata();
    const QString title = !meta.title.isEmpty() ? meta.title : m_playlist->currentItem().title;
    if (title.isEmpty() || m_engine->state() == engine::PlaybackState::Stopped) {
        setWindowTitle(QStringLiteral("MeMiPlayer"));
    } else {
        setWindowTitle(QStringLiteral("%1 — MeMiPlayer").arg(title));
    }
}

void MainWindow::showToast(const QString& message, ToastLevel level) {
    m_toastLabel->setText(message);
    m_toastLabel->setStyleSheet(
        level == ToastLevel::Error
            ? QStringLiteral("background-color: rgba(45, 16, 24, 230); color: #fecaca; "
                             "border: 1px solid #ef4444; border-radius: 8px; padding: 8px "
                             "14px; font-weight: 600;")
            : QStringLiteral("background-color: rgba(18, 22, 34, 220); color: #f8fafc; "
                             "border: 1px solid #7c5cff; border-radius: 8px; padding: 8px "
                             "14px; font-weight: 600;"));
    m_toastLabel->adjustSize();
    m_toastLabel->raise();
    m_toastLabel->show();
    m_toastTimer.start();
}

void MainWindow::applyVolumeChange(int volume) {
    const int clampedVolume = std::clamp(volume, 0, 150);
    m_engine->setVolume(clampedVolume);
    m_settings->setVolume(clampedVolume);
    showVolumeOsd(clampedVolume);
}

void MainWindow::showVolumeOsd(int volume) {
    if (!m_volumeOsd || !m_volumeOsdIcon || !m_volumeOsdPercent || !m_viewportStack) {
        return;
    }

    const bool muted = m_engine->isMuted();
    const int displayedVolume = muted ? 0 : volume;
    m_volumeOsdIcon->setPixmap(
        icons::make(muted ? icons::Name::Muted : icons::Name::Volume).pixmap(22, 22));
    m_volumeOsdPercent->setText(QStringLiteral("%1%").arg(displayedVolume));
    m_volumeOsd->setAccessibleName(
        m_i18n->trKey(QStringLiteral("ctrl.volume_osd_accessible")).arg(displayedVolume));
    m_volumeOsd->adjustSize();

    constexpr int margin = 18;
    const int maxX = (std::max)(margin, m_viewportStack->width() - m_volumeOsd->width() - margin);
    const int maxY = (std::max)(margin, m_viewportStack->height() - m_volumeOsd->height() - margin);
    int x = maxX;
    int y = margin;
    switch (m_settings->volumeOsdPosition()) {
    case settings::VolumeOsdPosition::TopLeft:
        x = margin;
        y = margin;
        break;
    case settings::VolumeOsdPosition::TopRight:
        break;
    case settings::VolumeOsdPosition::Center:
        x = (m_viewportStack->width() - m_volumeOsd->width()) / 2;
        y = (m_viewportStack->height() - m_volumeOsd->height()) / 2;
        break;
    case settings::VolumeOsdPosition::BottomLeft:
        x = margin;
        y = maxY;
        break;
    case settings::VolumeOsdPosition::BottomRight:
        y = maxY;
        break;
    }
    x = std::clamp(x, margin, maxX);
    y = std::clamp(y, margin, maxY);
    m_volumeOsd->move(x, y);
    m_volumeOsd->raise();
    m_volumeOsd->show();
    m_volumeOsdTimer.start();
}

void MainWindow::saveCurrentResumePosition() {
    if (!m_settings->resumePlaybackEnabled()) {
        return;
    }
    const QString src = m_engine->currentSource();
    if (!src.isEmpty() && m_engine->state() != engine::PlaybackState::Stopped) {
        m_resumeStore.recordPosition(src, m_engine->position(), m_engine->duration());
        if (!m_resumeStore.save()) {
            qWarning("MeMiPlayer: failed to persist resume playback history.");
        }
    }
}

void MainWindow::closeEvent(QCloseEvent* event) {
    saveCurrentResumePosition();
    if (!m_isMiniPlayer && !m_isFullscreen && !m_isPipMode) {
        m_settings->setMainWindowGeometry(saveGeometry());
    }
    m_settings->sync();
    QMainWindow::closeEvent(event);
}

void MainWindow::dragEnterEvent(QDragEnterEvent* event) {
    const bool hasMedia = event->mimeData()->hasUrls() || event->mimeData()->hasText();
    if (hasMedia && (event->possibleActions() & Qt::CopyAction)) {
        event->setDropAction(Qt::CopyAction);
        event->accept();
    }
}

void MainWindow::dropEvent(QDropEvent* event) {
    QStringList paths;
    if (event->mimeData()->hasUrls()) {
        for (const QUrl& u : event->mimeData()->urls()) {
            paths.push_back(u.isLocalFile() ? u.toLocalFile() : u.toString());
        }
    } else if (event->mimeData()->hasText()) {
        paths.push_back(event->mimeData()->text().trimmed());
    }
    if (!paths.isEmpty()) {
        openSources(paths, OpenMode::Replace);
        event->setDropAction(Qt::CopyAction);
        event->accept();
    }
}

void MainWindow::mouseMoveEvent(QMouseEvent* event) {
    if (m_isFullscreen) {
        m_controlsBar->show();
        m_videoWidget->unsetCursor();
        m_fullscreenHideTimer.start();
    }
    QMainWindow::mouseMoveEvent(event);
}

void MainWindow::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Escape) {
        if (m_isFullscreen) {
            onToggleFullscreen();
            event->accept();
            return;
        }
        if (m_isPipMode) {
            onTogglePictureInPicture();
            event->accept();
            return;
        }
    }
    QMainWindow::keyPressEvent(event);
}

void MainWindow::resizeEvent(QResizeEvent* event) {
    QMainWindow::resizeEvent(event);
    applyLayoutMode();
}

} // namespace memi::ui
