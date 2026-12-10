#pragma once

#include "settings/I18nManager.h"

#include <QDialog>
#include <QHash>
#include <QProcess>
#include <QStringList>

class QLabel;
class QLineEdit;
class QStandardItem;
class QListWidget;
class QSortFilterProxyModel;
class QStandardItemModel;
class QTableView;

namespace memi::ui {

class LibraryDialog final : public QDialog {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(LibraryDialog)

  public:
    explicit LibraryDialog(QStringList folders, QStringList supportedExtensions,
                           settings::I18nManager* i18n, QWidget* parent = nullptr);

    [[nodiscard]] QStringList folders() const;

  signals:
    void playRequested(const QString& path);

  private:
    void addFolder();
    void scanFolders();
    void scanNextFile();
    void updateSelection(const QModelIndex& proxyIndex);
    void loadArtwork(const QString& path);

    settings::I18nManager* m_i18n = nullptr;
    QStringList m_supportedExtensions;
    QListWidget* m_folderList = nullptr;
    QLineEdit* m_searchEdit = nullptr;
    QTableView* m_table = nullptr;
    QLabel* m_artworkLabel = nullptr;
    QLabel* m_metadataLabel = nullptr;
    QLabel* m_statusLabel = nullptr;
    QStandardItemModel* m_model = nullptr;
    QSortFilterProxyModel* m_proxy = nullptr;
    QProcess* m_probeProcess = nullptr;
    QProcess* m_artworkProcess = nullptr;
    QStringList m_scanQueue;
    QHash<QString, QStandardItem*> m_titleItemsByPath;
    QString m_currentProbePath;
    QString m_artworkCachePath;
};

} // namespace memi::ui
