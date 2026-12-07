#pragma once

#include <QKeySequence>
#include <QMap>
#include <QObject>
#include <QSettings>
#include <QString>

#include <memory>

namespace memi::settings {

/**
 * @brief Stores and manages user-configurable keyboard shortcuts.
 */
class ShortcutManager final : public QObject {
    Q_OBJECT

  public:
    explicit ShortcutManager(QObject* parent = nullptr);
    explicit ShortcutManager(const QString& iniFilePath, QObject* parent = nullptr);

    QKeySequence shortcut(const QString& actionId) const;
    void setShortcut(const QString& actionId, const QKeySequence& sequence);
    void resetToDefaults();

    QMap<QString, QKeySequence> allShortcuts() const { return m_shortcuts; }
    static QMap<QString, QKeySequence> defaultShortcuts();

  signals:
    void shortcutsChanged();

  private:
    void load();
    void save() const;

    std::unique_ptr<QSettings> m_settings;
    QMap<QString, QKeySequence> m_shortcuts;
};

} // namespace memi::settings
