#include "ui/PlayerControlsBar.h"

#include "playlist/PlaylistModel.h"
#include "ui/UiIcons.h"

#include <QHBoxLayout>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace memi::ui {

PlayerControlsBar::PlayerControlsBar(settings::I18nManager* i18n, QWidget* parent)
    : QWidget(parent), m_i18n(i18n) {
    setObjectName(QStringLiteral("glassPanel"));
    setAttribute(Qt::WA_StyledBackground, true);
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(14, 10, 14, 12);
    root->setSpacing(7);

    // Top deck status row (title + engine/DSP pills + time)
    m_infoRowWidget = new QWidget(this);
    auto* infoRow = new QHBoxLayout(m_infoRowWidget);
    infoRow->setContentsMargins(0, 0, 0, 0);
    infoRow->setSpacing(8);

    m_mediaTitleLabel = new QLabel(m_infoRowWidget);
    m_mediaTitleLabel->setStyleSheet(QStringLiteral("font-weight: 700; font-size: 13px;"));

    m_statePill = new QLabel(QStringLiteral("STOPPED"), m_infoRowWidget);
    m_statePill->setObjectName(QStringLiteral("dspPill"));

    m_hwPill = new QLabel(QStringLiteral("libmpv"), m_infoRowWidget);
    m_hwPill->setObjectName(QStringLiteral("dspPill"));

    m_dspPill = new QLabel(m_infoRowWidget);
    m_dspPill->setObjectName(QStringLiteral("dspPill"));
    m_dspPill->hide();

    m_timeLabel = new QLabel(QStringLiteral("00:00 / 00:00"), m_infoRowWidget);
    m_timeLabel->setMinimumWidth(110);
    m_timeLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_timeLabel->setStyleSheet(QStringLiteral("font-family: monospace; font-weight: 600;"));

    infoRow->addWidget(m_mediaTitleLabel, 1);
    infoRow->addWidget(m_hwPill);
    infoRow->addWidget(m_dspPill);
    infoRow->addWidget(m_statePill);
    infoRow->addSpacing(4);
    infoRow->addWidget(m_timeLabel);
    root->addWidget(m_infoRowWidget);

    // Seek row
    m_seekSlider = new SeekPreviewSlider(this);
    m_seekSlider->setFocusPolicy(Qt::NoFocus);
    root->addWidget(m_seekSlider);

    // Transport & utility buttons row
    auto* btnRow = new QHBoxLayout();
    btnRow->setSpacing(4);

    auto makeBtn = [this](icons::Name icon, bool checkable = false) {
        auto* b = new QToolButton(this);
        b->setObjectName(QStringLiteral("transportControlBtn"));
        b->setIcon(icons::make(icon));
        b->setIconSize(QSize(18, 18));
        b->setToolButtonStyle(Qt::ToolButtonIconOnly);
        b->setCheckable(checkable);
        b->setFocusPolicy(Qt::StrongFocus);
        b->setCursor(Qt::PointingHandCursor);
        b->setFixedSize(36, 34);
        return b;
    };

    m_prevBtn = makeBtn(icons::Name::Previous);
    m_playPauseBtn = makeBtn(icons::Name::Play);
    m_playPauseBtn->setObjectName(QStringLiteral("primaryPlayBtn"));
    m_playPauseBtn->setFixedSize(46, 40);
    m_playPauseBtn->setIconSize(QSize(20, 20));
    m_stopBtn = makeBtn(icons::Name::Stop);
    m_nextBtn = makeBtn(icons::Name::Next);
    m_shuffleBtn = makeBtn(icons::Name::Shuffle, true);
    m_repeatBtn = makeBtn(icons::Name::Repeat);

    m_speedCombo = new QComboBox(this);
    m_speedCombo->setFocusPolicy(Qt::StrongFocus);
    for (double spd : {0.25, 0.5, 0.75, 1.0, 1.25, 1.5, 2.0, 3.0, 4.0}) {
        m_speedCombo->addItem(QStringLiteral("%1x").arg(spd, 0, 'g', 3), spd);
    }
    m_speedCombo->setCurrentIndex(3); // 1.0x
    m_speedCombo->setMinimumWidth(68);

    m_muteBtn = makeBtn(icons::Name::Volume);
    m_volumeSlider = new QSlider(Qt::Horizontal, this);
    m_volumeSlider->setFocusPolicy(Qt::StrongFocus);
    m_volumeSlider->setRange(0, 150);
    m_volumeSlider->setValue(100);
    m_volumeSlider->setFixedWidth(96);

    m_volumeLabel = new QLabel(QStringLiteral("100%"), this);
    m_volumeLabel->setFixedWidth(40);
    m_volumeLabel->setStyleSheet(QStringLiteral("font-family: monospace; font-size: 12px;"));

    m_eqBtn = makeBtn(icons::Name::Equalizer);
    m_fxBtn = makeBtn(icons::Name::Effects);
    const auto makeLoopPointBtn = [this](const QString& text, const QString& objectName) {
        auto* button = new QToolButton(this);
        button->setObjectName(objectName);
        button->setText(text);
        button->setToolButtonStyle(Qt::ToolButtonTextOnly);
        button->setCheckable(true);
        button->setFocusPolicy(Qt::StrongFocus);
        button->setCursor(Qt::PointingHandCursor);
        button->setFixedSize(34, 34);
        return button;
    };
    m_loopABtn = makeLoopPointBtn(QStringLiteral("A"), QStringLiteral("loopPointA"));
    m_loopBBtn = makeLoopPointBtn(QStringLiteral("B"), QStringLiteral("loopPointB"));
    m_loopBBtn->setEnabled(false);
    m_loopClearBtn = makeBtn(icons::Name::Close);
    m_loopClearBtn->setObjectName(QStringLiteral("loopClearBtn"));
    m_loopClearBtn->setFixedSize(30, 34);
    m_loopClearBtn->setIconSize(QSize(14, 14));
    m_loopClearBtn->hide();
    m_bookmarkBtn = new QToolButton(this);
    m_bookmarkBtn->setObjectName(QStringLiteral("bookmarkBtn"));
    m_bookmarkBtn->setIcon(icons::make(icons::Name::Bookmark));
    m_bookmarkBtn->setIconSize(QSize(16, 16));
    m_bookmarkBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_bookmarkBtn->setPopupMode(QToolButton::MenuButtonPopup);
    m_bookmarkBtn->setFocusPolicy(Qt::StrongFocus);
    m_bookmarkBtn->setCursor(Qt::PointingHandCursor);
    m_bookmarkBtn->setMinimumHeight(34);
    m_bookmarkBtn->setEnabled(false);
    m_clipBtn = makeBtn(icons::Name::Clip);
    m_convertBtn = makeBtn(icons::Name::Convert);
    m_playlistBtn = makeBtn(icons::Name::Queue, true);
    m_onTopBtn = makeBtn(icons::Name::Pin, true);
    m_miniBtn = makeBtn(icons::Name::MiniPlayer, true);
    m_pipBtn = makeBtn(icons::Name::PictureInPicture, true);
    m_fullscreenBtn = makeBtn(icons::Name::Fullscreen);
    m_subtitleBtn = makeBtn(icons::Name::Subtitles);
    m_screenshotBtn = makeBtn(icons::Name::Screenshot);
    btnRow->addWidget(m_shuffleBtn);
    btnRow->addWidget(m_prevBtn);
    btnRow->addWidget(m_playPauseBtn);
    btnRow->addWidget(m_stopBtn);
    btnRow->addWidget(m_nextBtn);
    btnRow->addWidget(m_repeatBtn);
    btnRow->addSpacing(4);
    btnRow->addWidget(m_speedCombo);
    btnRow->addStretch(1);
    btnRow->addWidget(m_muteBtn);
    btnRow->addWidget(m_volumeSlider);
    btnRow->addWidget(m_volumeLabel);
    btnRow->addSpacing(4);
    btnRow->addWidget(m_bookmarkBtn);
    btnRow->addWidget(m_loopABtn);
    btnRow->addWidget(m_loopBBtn);
    btnRow->addWidget(m_loopClearBtn);
    btnRow->addWidget(m_eqBtn);
    btnRow->addWidget(m_fxBtn);
    btnRow->addWidget(m_clipBtn);
    btnRow->addWidget(m_convertBtn);
    btnRow->addWidget(m_playlistBtn);
    btnRow->addWidget(m_onTopBtn);
    btnRow->addWidget(m_miniBtn);
    btnRow->addWidget(m_pipBtn);
    btnRow->addWidget(m_fullscreenBtn);
    btnRow->addWidget(m_subtitleBtn);
    btnRow->addWidget(m_screenshotBtn);

    root->addLayout(btnRow);

    connect(m_seekSlider, &SeekPreviewSlider::seekRequested, this,
            &PlayerControlsBar::seekRequested);
    connect(m_seekSlider, &SeekPreviewSlider::hoverTimeChanged, this,
            &PlayerControlsBar::hoverTimeChanged);
    connect(m_playPauseBtn, &QToolButton::clicked, this, &PlayerControlsBar::playPauseClicked);
    connect(m_stopBtn, &QToolButton::clicked, this, &PlayerControlsBar::stopClicked);
    connect(m_prevBtn, &QToolButton::clicked, this, &PlayerControlsBar::prevClicked);
    connect(m_nextBtn, &QToolButton::clicked, this, &PlayerControlsBar::nextClicked);
    connect(m_shuffleBtn, &QToolButton::clicked, this, &PlayerControlsBar::shuffleToggled);
    connect(m_repeatBtn, &QToolButton::clicked, this, &PlayerControlsBar::repeatCycled);
    connect(m_muteBtn, &QToolButton::clicked, this, &PlayerControlsBar::muteToggled);
    connect(m_volumeSlider, &QSlider::valueChanged, this, [this](int val) {
        m_volumeLabel->setText(QStringLiteral("%1%").arg(val));
        emit volumeChanged(val);
    });
    connect(m_speedCombo, QOverload<int>::of(&QComboBox::activated), this,
            [this](int idx) { emit speedSelected(m_speedCombo->itemData(idx).toDouble()); });
    connect(m_eqBtn, &QToolButton::clicked, this, &PlayerControlsBar::equalizerClicked);
    connect(m_fxBtn, &QToolButton::clicked, this, &PlayerControlsBar::videoEffectsClicked);
    connect(m_loopABtn, &QToolButton::clicked, this, &PlayerControlsBar::loopPointAClicked);
    connect(m_loopBBtn, &QToolButton::clicked, this, &PlayerControlsBar::loopPointBClicked);
    connect(m_loopClearBtn, &QToolButton::clicked, this, &PlayerControlsBar::loopClearClicked);
    connect(m_bookmarkBtn, &QToolButton::clicked, this, &PlayerControlsBar::bookmarkClicked);
    connect(m_clipBtn, &QToolButton::clicked, this, &PlayerControlsBar::exportClipClicked);
    connect(m_convertBtn, &QToolButton::clicked, this, &PlayerControlsBar::convertClicked);
    connect(m_playlistBtn, &QToolButton::clicked, this, &PlayerControlsBar::playlistToggled);
    connect(m_onTopBtn, &QToolButton::clicked, this, &PlayerControlsBar::alwaysOnTopToggled);
    connect(m_miniBtn, &QToolButton::clicked, this, &PlayerControlsBar::miniPlayerToggled);
    connect(m_pipBtn, &QToolButton::clicked, this, &PlayerControlsBar::pipToggled);
    connect(m_fullscreenBtn, &QToolButton::clicked, this, &PlayerControlsBar::fullscreenToggled);
    connect(m_subtitleBtn, &QToolButton::clicked, this, &PlayerControlsBar::subtitleClicked);
    connect(m_screenshotBtn, &QToolButton::clicked, this, &PlayerControlsBar::screenshotClicked);

    retranslate();
}

void PlayerControlsBar::setPlaybackState(engine::PlaybackState state) {
    m_state = state;
    m_playPauseBtn->setIcon(icons::make(
        state == engine::PlaybackState::Playing ? icons::Name::Pause : icons::Name::Play));
    switch (state) {
    case engine::PlaybackState::Playing:
        m_statePill->setText(QStringLiteral("PLAYING"));
        break;
    case engine::PlaybackState::Paused:
        m_statePill->setText(QStringLiteral("PAUSED"));
        break;
    case engine::PlaybackState::Loading:
        m_statePill->setText(QStringLiteral("LOADING"));
        break;
    case engine::PlaybackState::Stopped:
        m_statePill->setText(QStringLiteral("STOPPED"));
        break;
    }
    retranslate();
}

void PlayerControlsBar::setMediaInfo(const QString& title, const QString& detailTag) {
    m_mediaTitle = title;
    if (title.isEmpty()) {
        m_mediaTitleLabel->setText(m_i18n ? m_i18n->trKey(QStringLiteral("deck.no_media"))
                                          : QString());
    } else if (detailTag.isEmpty()) {
        m_mediaTitleLabel->setText(title);
    } else {
        m_mediaTitleLabel->setText(QStringLiteral("%1  •  %2").arg(title, detailTag));
    }
}

void PlayerControlsBar::setDspStatus(bool eqActive, bool compActive, bool normActive,
                                     const QString& hwLabel) {
    m_hwPill->setText(hwLabel.isEmpty() ? QStringLiteral("libmpv")
                                        : QStringLiteral("libmpv · %1").arg(hwLabel));

    QStringList parts;
    if (eqActive) {
        parts << QStringLiteral("10-Band EQ");
    }
    if (compActive) {
        parts << QStringLiteral("Comp");
    }
    if (normActive) {
        parts << QStringLiteral("Norm");
    }
    if (parts.isEmpty()) {
        m_dspPill->hide();
    } else {
        m_dspPill->setText(parts.join(QStringLiteral(" · ")));
        m_dspPill->show();
    }
}

void PlayerControlsBar::setPosition(double seconds, double durationSeconds) {
    m_seekSlider->setDurationSeconds(durationSeconds);
    if (!m_seekSlider->isSliderDown() && durationSeconds > 0.0) {
        const int posVal = static_cast<int>(std::clamp(seconds / durationSeconds, 0.0, 1.0) *
                                            m_seekSlider->maximum());
        m_seekSlider->blockSignals(true);
        m_seekSlider->setValue(posVal);
        m_seekSlider->blockSignals(false);
    } else if (durationSeconds <= 0.0) {
        m_seekSlider->blockSignals(true);
        m_seekSlider->setValue(0);
        m_seekSlider->blockSignals(false);
    }

    QString posStr = playlist::PlaylistModel::formatDuration(seconds);
    if (posStr.isEmpty()) {
        posStr = QStringLiteral("00:00");
    }
    QString durStr = playlist::PlaylistModel::formatDuration(durationSeconds);
    if (durStr.isEmpty()) {
        durStr = QStringLiteral("00:00");
    }
    m_timeLabel->setText(QStringLiteral("%1 / %2").arg(posStr, durStr));
}

void PlayerControlsBar::setVolume(int volume) {
    m_volumeSlider->blockSignals(true);
    m_volumeSlider->setValue(std::clamp(volume, 0, 150));
    m_volumeSlider->blockSignals(false);
    m_volumeLabel->setText(QStringLiteral("%1%").arg(volume));
}

void PlayerControlsBar::setMuted(bool muted) {
    m_muted = muted;
    m_muteBtn->setIcon(icons::make(muted ? icons::Name::Muted : icons::Name::Volume));
}

void PlayerControlsBar::setSpeed(double rate) {
    int bestIdx = 3;
    double bestDiff = 999.0;
    for (int i = 0; i < m_speedCombo->count(); ++i) {
        const double diff = std::abs(m_speedCombo->itemData(i).toDouble() - rate);
        if (diff < bestDiff) {
            bestDiff = diff;
            bestIdx = i;
        }
    }
    m_speedCombo->blockSignals(true);
    m_speedCombo->setCurrentIndex(bestIdx);
    m_speedCombo->blockSignals(false);
}

void PlayerControlsBar::setShuffle(bool enabled) {
    m_shuffleBtn->setChecked(enabled);
}

void PlayerControlsBar::setRepeatMode(playlist::RepeatMode mode) {
    m_repeatMode = mode;
    switch (mode) {
    case playlist::RepeatMode::Off:
        m_repeatBtn->setIcon(icons::make(icons::Name::Repeat));
        m_repeatBtn->setChecked(false);
        break;
    case playlist::RepeatMode::All:
        m_repeatBtn->setIcon(icons::make(icons::Name::Repeat));
        m_repeatBtn->setChecked(true);
        break;
    case playlist::RepeatMode::One:
        m_repeatBtn->setIcon(icons::make(icons::Name::RepeatOne));
        m_repeatBtn->setChecked(true);
        break;
    }
    m_repeatBtn->setCheckable(mode != playlist::RepeatMode::Off);
    retranslate();
}

void PlayerControlsBar::setPlaylistVisible(bool visible) {
    m_playlistBtn->setChecked(visible);
}

void PlayerControlsBar::setMiniMode(bool mini) {
    m_miniMode = mini;
    m_miniBtn->setChecked(mini);
    m_infoRowWidget->setVisible(!mini);
    m_shuffleBtn->setVisible(!mini);
    m_repeatBtn->setVisible(!mini);
    m_speedCombo->setVisible(!mini);
    m_eqBtn->setVisible(!mini);
    m_fxBtn->setVisible(!mini);
    m_loopABtn->setVisible(!mini);
    m_loopBBtn->setVisible(!mini);
    m_loopClearBtn->setVisible(!mini && m_loopPointA.has_value());
    m_bookmarkBtn->setVisible(!mini);
    m_clipBtn->setVisible(!mini);
    m_convertBtn->setVisible(!mini);
    m_playlistBtn->setVisible(!mini);
    m_subtitleBtn->setVisible(!mini);
    m_screenshotBtn->setVisible(!mini);
    m_volumeLabel->setVisible(!mini);
}

void PlayerControlsBar::setPipMode(bool pip) {
    m_pipBtn->setChecked(pip);
}

void PlayerControlsBar::setAbLoopState(std::optional<double> pointA, std::optional<double> pointB) {
    if (!pointA) {
        pointB.reset();
    }
    if (pointA && pointB && *pointB <= *pointA) {
        pointB.reset();
    }

    m_loopPointA = pointA;
    m_loopPointB = pointB;
    const bool hasA = m_loopPointA.has_value();
    const bool hasB = m_loopPointB.has_value();
    m_loopABtn->setChecked(hasA);
    m_loopBBtn->setChecked(hasB);
    m_loopBBtn->setEnabled(m_mediaAvailable && hasA);
    m_loopClearBtn->setVisible(!m_miniMode && hasA);
    m_loopClearBtn->setEnabled(m_mediaAvailable && hasA);

    QString loopSummary;
    if (m_i18n) {
        const auto formatTime = [](double seconds) {
            const QString value = playlist::PlaylistModel::formatDuration(seconds);
            return value.isEmpty() ? QStringLiteral("00:00") : value;
        };
        const QString aTime = hasA ? formatTime(*m_loopPointA) : QString();
        const QString bTime = hasB ? formatTime(*m_loopPointB) : QString();
        if (hasB) {
            loopSummary = m_i18n->trKey(QStringLiteral("ctrl.ab_loop_status"))
                              .arg(aTime, bTime, formatTime(*m_loopPointB - *m_loopPointA));
        } else if (hasA) {
            loopSummary = m_i18n->trKey(QStringLiteral("ctrl.ab_loop_pending")).arg(aTime);
        }

        const QString aTip = hasA ? m_i18n->trKey(QStringLiteral("ctrl.ab_point_a")).arg(aTime)
                                  : m_i18n->trKey(QStringLiteral("action.ab_set_a"));
        const QString bTip = hasB ? m_i18n->trKey(QStringLiteral("ctrl.ab_point_b")).arg(bTime)
                                  : m_i18n->trKey(QStringLiteral("action.ab_set_b"));
        m_loopABtn->setToolTip(aTip);
        m_loopABtn->setAccessibleName(aTip);
        m_loopBBtn->setToolTip(bTip);
        m_loopBBtn->setAccessibleName(bTip);
        const QString clearTip = m_i18n->trKey(QStringLiteral("action.ab_clear_loop"));
        m_loopClearBtn->setToolTip(clearTip);
        m_loopClearBtn->setAccessibleName(clearTip);
    }
    m_seekSlider->setLoopPoints(m_loopPointA, m_loopPointB, loopSummary);
}

void PlayerControlsBar::setMediaAvailable(bool available) {
    m_mediaAvailable = available;
    m_bookmarkBtn->setEnabled(available);
    m_loopABtn->setEnabled(available);
    m_loopBBtn->setEnabled(available && m_loopPointA.has_value());
    m_loopClearBtn->setEnabled(available && m_loopPointA.has_value());
}

void PlayerControlsBar::setBookmarksMenu(QMenu* menu) {
    m_bookmarkBtn->setMenu(menu);
}

void PlayerControlsBar::setAlwaysOnTop(bool onTop) {
    m_onTopBtn->setChecked(onTop);
}

void PlayerControlsBar::retranslate() {
    if (!m_i18n) {
        return;
    }
    if (m_mediaTitle.isEmpty()) {
        m_mediaTitleLabel->setText(m_i18n->trKey(QStringLiteral("deck.no_media")));
    }
    const QString playText =
        m_i18n->trKey(m_state == engine::PlaybackState::Playing ? QStringLiteral("ctrl.pause")
                                                                : QStringLiteral("ctrl.play"));
    m_playPauseBtn->setToolTip(playText);
    m_playPauseBtn->setAccessibleName(playText);
    m_stopBtn->setToolTip(m_i18n->trKey(QStringLiteral("ctrl.stop")));
    m_stopBtn->setAccessibleName(m_stopBtn->toolTip());
    m_prevBtn->setToolTip(m_i18n->trKey(QStringLiteral("ctrl.prev")));
    m_prevBtn->setAccessibleName(m_prevBtn->toolTip());
    m_nextBtn->setToolTip(m_i18n->trKey(QStringLiteral("ctrl.next")));
    m_nextBtn->setAccessibleName(m_nextBtn->toolTip());
    m_shuffleBtn->setToolTip(m_i18n->trKey(QStringLiteral("ctrl.shuffle")));
    m_shuffleBtn->setAccessibleName(m_shuffleBtn->toolTip());

    QString repKey = QStringLiteral("ctrl.repeat_off");
    switch (m_repeatMode) {
    case playlist::RepeatMode::Off:
        repKey = QStringLiteral("ctrl.repeat_off");
        break;
    case playlist::RepeatMode::All:
        repKey = QStringLiteral("ctrl.repeat_all");
        break;
    case playlist::RepeatMode::One:
        repKey = QStringLiteral("ctrl.repeat_one");
        break;
    }
    m_repeatBtn->setToolTip(m_i18n->trKey(repKey));
    m_repeatBtn->setAccessibleName(m_repeatBtn->toolTip());
    m_eqBtn->setToolTip(m_i18n->trKey(QStringLiteral("action.equalizer")));
    m_eqBtn->setAccessibleName(m_eqBtn->toolTip());
    m_fxBtn->setToolTip(m_i18n->trKey(QStringLiteral("action.video_effects")));
    m_fxBtn->setAccessibleName(m_fxBtn->toolTip());
    m_loopABtn->setToolTip(m_i18n->trKey(QStringLiteral("action.ab_set_a")));
    m_loopABtn->setAccessibleName(m_loopABtn->toolTip());
    m_loopBBtn->setToolTip(m_i18n->trKey(QStringLiteral("action.ab_set_b")));
    m_loopBBtn->setAccessibleName(m_loopBBtn->toolTip());
    m_loopClearBtn->setToolTip(m_i18n->trKey(QStringLiteral("action.ab_clear_loop")));
    m_loopClearBtn->setAccessibleName(m_loopClearBtn->toolTip());
    m_bookmarkBtn->setText(m_i18n->trKey(QStringLiteral("ctrl.bookmark")));
    m_bookmarkBtn->setToolTip(m_i18n->trKey(QStringLiteral("ctrl.bookmark_tooltip")));
    m_bookmarkBtn->setAccessibleName(m_bookmarkBtn->toolTip());
    m_clipBtn->setToolTip(m_i18n->trKey(QStringLiteral("ctrl.export_clip")));
    m_clipBtn->setAccessibleName(m_clipBtn->toolTip());
    m_convertBtn->setToolTip(m_i18n->trKey(QStringLiteral("action.convert")));
    m_convertBtn->setAccessibleName(m_convertBtn->toolTip());
    m_playlistBtn->setToolTip(m_i18n->trKey(QStringLiteral("ctrl.playlist")));
    m_playlistBtn->setAccessibleName(m_playlistBtn->toolTip());
    m_onTopBtn->setToolTip(m_i18n->trKey(QStringLiteral("ctrl.ontop")));
    m_onTopBtn->setAccessibleName(m_onTopBtn->toolTip());
    m_miniBtn->setToolTip(m_i18n->trKey(QStringLiteral("ctrl.mini")));
    m_miniBtn->setAccessibleName(m_miniBtn->toolTip());
    m_pipBtn->setToolTip(m_i18n->trKey(QStringLiteral("ctrl.pip")));
    m_pipBtn->setAccessibleName(m_pipBtn->toolTip());
    m_fullscreenBtn->setToolTip(m_i18n->trKey(QStringLiteral("ctrl.fullscreen")));
    m_fullscreenBtn->setAccessibleName(m_fullscreenBtn->toolTip());
    m_subtitleBtn->setToolTip(m_i18n->trKey(QStringLiteral("action.load_sub")));
    m_subtitleBtn->setAccessibleName(m_subtitleBtn->toolTip());
    m_screenshotBtn->setToolTip(m_i18n->trKey(QStringLiteral("action.screenshot")));
    m_screenshotBtn->setAccessibleName(m_screenshotBtn->toolTip());
    m_muteBtn->setToolTip(
        m_i18n->trKey(m_muted ? QStringLiteral("ctrl.unmute") : QStringLiteral("ctrl.mute")));
    m_muteBtn->setAccessibleName(m_muteBtn->toolTip());
    m_volumeSlider->setAccessibleName(m_i18n->trKey(QStringLiteral("ctrl.volume")));
    m_speedCombo->setAccessibleName(m_i18n->trKey(QStringLiteral("ctrl.speed")));
    setAbLoopState(m_loopPointA, m_loopPointB);
}

} // namespace memi::ui
