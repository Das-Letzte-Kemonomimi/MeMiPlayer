#pragma once

#include <QColor>
#include <QIcon>

namespace memi::ui::icons {

enum class Name {
    Settings,
    Appearance,
    Playback,
    Services,
    Keyboard,
    Updates,
    About,
    FolderOpen,
    Equalizer,
    Effects,
    Convert,
    Fullscreen,
    MiniPlayer,
    Queue,
    Previous,
    Next,
    Play,
    Pause,
    Stop,
    Shuffle,
    Repeat,
    RepeatOne,
    Volume,
    Muted,
    Clip,
    Pin,
    Bookmark,
    PictureInPicture,
    Subtitles,
    Screenshot,
    Close,
    Refresh,
    Download,
    Check,
    Warning,
    Release,
};

QIcon make(Name name);
QIcon make(Name name, const QColor& color, const QColor& checkedColor = QColor(255, 255, 255));

} // namespace memi::ui::icons
