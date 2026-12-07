#include "settings/ShortcutManager.h"

namespace memi::settings {

ShortcutManager::ShortcutManager(QObject* parent)
    : QObject(parent), m_settings(std::make_unique<QSettings>(QStringLiteral("MeMiPlayer"),
                                                              QStringLiteral("MeMiPlayer"))) {
    load();
}

ShortcutManager::ShortcutManager(const QString& iniFilePath, QObject* parent)
    : QObject(parent), m_settings(std::make_unique<QSettings>(iniFilePath, QSettings::IniFormat)) {
    load();
}

QMap<QString, QKeySequence> ShortcutManager::defaultShortcuts() {
    return {
        {QStringLiteral("play_pause"), QKeySequence(Qt::Key_Space)},
        {QStringLiteral("stop"), QKeySequence(Qt::Key_S)},
        {QStringLiteral("seek_backward"), QKeySequence(Qt::Key_Left)},
        {QStringLiteral("seek_forward"), QKeySequence(Qt::Key_Right)},
        {QStringLiteral("seek_backward_short"), QKeySequence(Qt::SHIFT | Qt::Key_Left)},
        {QStringLiteral("seek_forward_short"), QKeySequence(Qt::SHIFT | Qt::Key_Right)},
        {QStringLiteral("seek_backward_long"), QKeySequence(Qt::CTRL | Qt::Key_Left)},
        {QStringLiteral("seek_forward_long"), QKeySequence(Qt::CTRL | Qt::Key_Right)},
        {QStringLiteral("volume_up"), QKeySequence(Qt::Key_Up)},
        {QStringLiteral("volume_down"), QKeySequence(Qt::Key_Down)},
        {QStringLiteral("mute"), QKeySequence(Qt::Key_M)},
        {QStringLiteral("fullscreen"), QKeySequence(Qt::Key_F)},
        {QStringLiteral("mini_player"), QKeySequence(Qt::CTRL | Qt::Key_M)},
        {QStringLiteral("pip_mode"), QKeySequence(Qt::ALT | Qt::Key_P)},
        {QStringLiteral("always_on_top"), QKeySequence(Qt::Key_T)},
        {QStringLiteral("ab_set_a"), QKeySequence(Qt::ALT | Qt::Key_BracketLeft)},
        {QStringLiteral("ab_set_b"), QKeySequence(Qt::ALT | Qt::Key_BracketRight)},
        {QStringLiteral("ab_clear"), QKeySequence(Qt::ALT | Qt::Key_Backslash)},
        {QStringLiteral("screenshot"), QKeySequence(Qt::Key_F12)},
        {QStringLiteral("speed_up"), QKeySequence(Qt::Key_BracketRight)},
        {QStringLiteral("speed_down"), QKeySequence(Qt::Key_BracketLeft)},
        {QStringLiteral("speed_reset"), QKeySequence(Qt::Key_Backspace)},
        {QStringLiteral("next_track"), QKeySequence(Qt::Key_N)},
        {QStringLiteral("prev_track"), QKeySequence(Qt::Key_P)},
        {QStringLiteral("sub_delay_minus"), QKeySequence(Qt::Key_Z)},
        {QStringLiteral("sub_delay_plus"), QKeySequence(Qt::Key_X)},
        {QStringLiteral("audio_delay_minus"), QKeySequence(Qt::Key_J)},
        {QStringLiteral("audio_delay_plus"), QKeySequence(Qt::Key_K)},
        {QStringLiteral("open_file"), QKeySequence(Qt::CTRL | Qt::Key_O)},
        {QStringLiteral("open_url"), QKeySequence(Qt::CTRL | Qt::Key_U)},
        {QStringLiteral("toggle_playlist"), QKeySequence(Qt::CTRL | Qt::Key_L)},
    };
}

void ShortcutManager::load() {
    m_shortcuts = defaultShortcuts();
    m_settings->beginGroup(QStringLiteral("shortcuts"));
    for (auto it = m_shortcuts.begin(); it != m_shortcuts.end(); ++it) {
        if (m_settings->contains(it.key())) {
            it.value() = QKeySequence(m_settings->value(it.key()).toString());
        }
    }
    m_settings->endGroup();
}

void ShortcutManager::save() const {
    m_settings->beginGroup(QStringLiteral("shortcuts"));
    for (auto it = m_shortcuts.cbegin(); it != m_shortcuts.cend(); ++it) {
        m_settings->setValue(it.key(), it.value().toString(QKeySequence::PortableText));
    }
    m_settings->endGroup();
    m_settings->sync();
}

QKeySequence ShortcutManager::shortcut(const QString& actionId) const {
    return m_shortcuts.value(actionId);
}

void ShortcutManager::setShortcut(const QString& actionId, const QKeySequence& sequence) {
    if (!m_shortcuts.contains(actionId)) {
        return;
    }
    if (m_shortcuts[actionId] != sequence) {
        m_shortcuts[actionId] = sequence;
        save();
        emit shortcutsChanged();
    }
}

void ShortcutManager::resetToDefaults() {
    m_shortcuts = defaultShortcuts();
    save();
    emit shortcutsChanged();
}

} // namespace memi::settings
