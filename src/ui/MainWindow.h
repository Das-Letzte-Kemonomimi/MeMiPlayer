#pragma once

#include "app/CliParser.h"
#include "engine/AudioSpectrumExtractor.h"
#include "engine/FramePreviewer.h"
#include "engine/MpvPlayerEngine.h"
#include "engine/VideoWidget.h"
#include "platform/MediaSessionBridge.h"
#include "playlist/PlaylistManager.h"
#include "settings/AppSettings.h"
#include "settings/AppUpdater.h"
#include "settings/I18nManager.h"
#include "settings/ResumeHistoryStore.h"
#include "settings/ShortcutManager.h"
#include "ui/AudioVisualizerWidget.h"
#include "ui/PlayerControlsBar.h"
#include "ui/PlaylistPanel.h"

#include <QAction>
#include <QFrame>
#include <QLabel>
#include <QMainWindow>
#include <QMenu>
#include <QResizeEvent>
#include <QShortcut>
#include <QSplitter>
#include <QStackedWidget>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

#include <cstdint>
#include <optional>

namespace memi::ui {

class DlnaCastController;
class SettingsDialog;

enum class OpenMode : uint8_t {
    Replace = 0,
    Enqueue,
};

enum class ResumePolicy : uint8_t {
    AllowResume = 0,
    SkipResume,
};

enum class ToastLevel : uint8_t {
    Info = 0,
    Error,
};

class MainWindow final : public QMainWindow {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(MainWindow)

  public:
    explicit MainWindow(const app::CliOptions& cliOpts, QWidget* parent = nullptr);
    ~MainWindow() override;

  public slots:
    void openSources(const QStringList& sources, OpenMode openMode = OpenMode::Replace,
                     ResumePolicy resumePolicy = ResumePolicy::AllowResume);

  protected:
    void closeEvent(QCloseEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

  private slots:
    void onOpenFiles();
    void onOpenFolder();
    void onShowLibrary();
    void onOpenUrl();
    void onOpenRemoteMedia();
    void onSearchYouTube();
    void onLoadSubtitleFile();
    void onSearchSubtitles();
    void onCastToDlna();
    void onAddBookmark();
    void onQuickBookmark();
    void onAdjustSubtitleDelay(double deltaSeconds);
    void onLoadPlaylist();
    void onSavePlaylist();
    void onTakeScreenshot();
    void onToggleFullscreen();
    void onToggleAlwaysOnTop();
    void onToggleMiniPlayer();
    void onTogglePictureInPicture();
    void onSetLoopA();
    void onSetLoopB();
    void onClearAbLoop();
    void onExportAbClip();
    void onTogglePlaylist();
    void onToggleVisualizer();
    void onShowEqualizer();
    void onShowVideoEffects();
    void onShowSubtitleSettings();
    void onShowConvertDialog();
    void onShowSettings();
    void onShowUpdates();
    void onShowFormats();
    void onShowAbout();

    void onContextMenuRequested(const QPoint& globalPos);
    void onMediaLoaded(const QString& source);
    void onMetadataChanged(const engine::MediaMetadata& meta);
    void onTracksChanged(const QList<engine::TrackInfo>& tracks);
    void onChaptersChanged(const QList<engine::ChapterInfo>& chapters);
    void onEndOfFileReached(memi::engine::EndOfFileStatus status);
    void onEngineError(const QString& msg);
    void onCurrentPlaylistItemChanged(int index, const playlist::MediaItem& item);

  private:
    void createMenusAndActions();
    void setupConnections();
    void applySavedSettings();
    void applyShortcuts();
    void retranslateUi();
    void rebuildTrackAndChapterMenus();
    void rebuildRecentMenu();
    void rebuildBookmarksMenu();
    void updateWindowTitle();
    void updateViewportMode();
    void showToast(const QString& message, ToastLevel level = ToastLevel::Info);
    void saveCurrentResumePosition();
    void setWindowOnTopFlag(bool onTop);
    void openSettingsAtTab(int tabIndex);
    void refreshUpdateButton();
    void refreshBranding();
    void refreshDspBadges();
    void refreshHeaderQueueLabel();
    void applyLayoutMode();
    void syncMediaSession();
    void syncNextGaplessTrack();
    void applyVolumeChange(int volume);
    void showVolumeOsd(int volume);
    void updateTrackPreferenceContext(const QString& source, bool reset);
    void applyTrackPreferences(const QList<engine::TrackInfo>& tracks);
    void saveTrackPreference(engine::TrackType type, int trackId);

    settings::AppSettings* m_settings = nullptr;
    settings::ResumeHistoryStore m_resumeStore;
    settings::ShortcutManager* m_shortcuts = nullptr;
    settings::I18nManager* m_i18n = nullptr;
    settings::AppUpdater* m_updater = nullptr;
    platform::MediaSessionBridge* m_mediaSession = nullptr;

    engine::MpvPlayerEngine* m_engine = nullptr;
    engine::FramePreviewer* m_framePreviewer = nullptr;
    engine::AudioSpectrumExtractor* m_spectrumExtractor = nullptr;
    playlist::PlaylistManager* m_playlist = nullptr;
    DlnaCastController* m_dlnaCastController = nullptr;

    QVBoxLayout* m_centralLayout = nullptr;
    QStackedWidget* m_mainPageStack = nullptr;
    QWidget* m_playerPage = nullptr;
    SettingsDialog* m_settingsPage = nullptr;
    QFrame* m_topHeaderCard = nullptr;
    QToolButton* m_navNowPlayingBtn = nullptr;
    QToolButton* m_navEqBtn = nullptr;
    QToolButton* m_navFxBtn = nullptr;
    QToolButton* m_navConvertBtn = nullptr;
    QToolButton* m_navQueueBtn = nullptr;
    QToolButton* m_navOpenBtn = nullptr;
    QToolButton* m_navFullscreenBtn = nullptr;
    QToolButton* m_navMiniBtn = nullptr;
    QToolButton* m_navSettingsBtn = nullptr;

    QSplitter* m_splitter = nullptr;
    QStackedWidget* m_viewportStack = nullptr;
    engine::VideoWidget* m_videoWidget = nullptr;
    AudioVisualizerWidget* m_visualizer = nullptr;
    PlaylistPanel* m_playlistPanel = nullptr;
    PlayerControlsBar* m_controlsBar = nullptr;

    QLabel* m_toastLabel = nullptr;
    QFrame* m_volumeOsd = nullptr;
    QLabel* m_volumeOsdIcon = nullptr;
    QLabel* m_volumeOsdPercent = nullptr;
    QTimer m_toastTimer;
    QTimer m_volumeOsdTimer;
    QTimer m_resumeSaveTimer;
    QTimer m_fullscreenHideTimer;
    QTimer m_sleepTimer;

    // Menus
    QMenu* m_fileMenu = nullptr;
    QMenu* m_recentMenu = nullptr;
    QMenu* m_playbackMenu = nullptr;
    QMenu* m_speedMenu = nullptr;
    QMenu* m_audioMenu = nullptr;
    QMenu* m_audioTrackMenu = nullptr;
    QMenu* m_videoMenu = nullptr;
    QMenu* m_aspectMenu = nullptr;
    QMenu* m_subMenu = nullptr;
    QMenu* m_subTrackMenu = nullptr;
    QMenu* m_bookmarksMenu = nullptr;
    QMenu* m_sleepTimerMenu = nullptr;
    QMenu* m_chaptersMenu = nullptr;
    QMenu* m_playlistMenu = nullptr;
    QMenu* m_toolsMenu = nullptr;
    QMenu* m_themeMenu = nullptr;
    QMenu* m_langMenu = nullptr;
    QMenu* m_helpMenu = nullptr;

    // Key Actions
    QAction* m_openFileAct = nullptr;
    QAction* m_openFolderAct = nullptr;
    QAction* m_openUrlAct = nullptr;
    QAction* m_remoteMediaAct = nullptr;
    QAction* m_youtubeSearchAct = nullptr;
    QAction* m_convertAct = nullptr;
    QAction* m_quitAct = nullptr;
    QAction* m_playPauseAct = nullptr;
    QAction* m_stopAct = nullptr;
    QAction* m_prevAct = nullptr;
    QAction* m_nextAct = nullptr;
    QAction* m_seekBackAct = nullptr;
    QAction* m_seekFwdAct = nullptr;
    QAction* m_muteAct = nullptr;
    QAction* m_eqAct = nullptr;
    QAction* m_videoEffectsAct = nullptr;
    QAction* m_deinterlaceAct = nullptr;
    QAction* m_fullscreenAct = nullptr;
    QAction* m_onTopAct = nullptr;
    QAction* m_miniAct = nullptr;
    QAction* m_pipAct = nullptr;
    QAction* m_abSetAAct = nullptr;
    QAction* m_abSetBAct = nullptr;
    QAction* m_abClearAct = nullptr;
    QAction* m_exportClipAct = nullptr;
    QAction* m_screenshotAct = nullptr;
    QAction* m_loadSubAct = nullptr;
    QAction* m_searchSubtitlesAct = nullptr;
    QAction* m_subDelayDownAct = nullptr;
    QAction* m_subDelayUpAct = nullptr;
    QAction* m_subDelayResetAct = nullptr;
    QAction* m_subSettingsAct = nullptr;
    QAction* m_addBookmarkAct = nullptr;
    QAction* m_togglePlaylistAct = nullptr;
    QAction* m_toggleVisualizerAct = nullptr;
    QAction* m_loadPlaylistAct = nullptr;
    QAction* m_savePlaylistAct = nullptr;
    QAction* m_clearPlaylistAct = nullptr;
    QAction* m_libraryAct = nullptr;
    QAction* m_castAct = nullptr;
    QAction* m_stopCastingAct = nullptr;
    QAction* m_settingsAct = nullptr;
    QAction* m_formatsAct = nullptr;
    QAction* m_checkUpdatesAct = nullptr;
    QAction* m_aboutAct = nullptr;
    QLabel* m_versionBadge = nullptr;
    QLabel* m_devBadge = nullptr;
    QLabel* m_brandIconLbl = nullptr;
    QLabel* m_brandTitleLbl = nullptr;
    QToolButton* m_updateBtn = nullptr;
    QAction* m_themeDarkAct = nullptr;
    QAction* m_themeLightAct = nullptr;
    QAction* m_langPlAct = nullptr;
    QAction* m_langEnAct = nullptr;

    QList<QShortcut*> m_dynamicShortcuts;

    bool m_isFullscreen = false;
    bool m_isMiniPlayer = false;
    bool m_isPipMode = false;
    bool m_isAlwaysOnTop = false;
    bool m_sleepAtEndOfTrack = false;
    bool m_forceVisualizer = false;
    bool m_noResumeNextLoad = false;
    bool m_suppressNextEngineLoad = false;
    double m_audioDelaySec = 0.0;
    std::optional<double> m_loopA;
    std::optional<double> m_loopB;
    QString m_trackPreferenceFolder;
    bool m_audioTrackPreferenceApplied = false;
    bool m_subtitleTrackPreferenceApplied = false;
    QByteArray m_preMiniGeometry;
    bool m_preMiniPlaylistVisible = true;
    QByteArray m_prePipGeometry;
    bool m_prePipPlaylistVisible = true;
    QString m_spectrumSource;
};

} // namespace memi::ui
