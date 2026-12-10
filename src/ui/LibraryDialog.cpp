#include "ui/LibraryDialog.h"

#include "playlist/PlaylistManager.h"
#include "playlist/PlaylistModel.h"

#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSet>
#include <QSortFilterProxyModel>
#include <QStandardItem>
#include <QStandardItemModel>
#include <QStandardPaths>
#include <QTableView>
#include <QVBoxLayout>

namespace memi::ui {

namespace {
constexpr int kPathRole = Qt::UserRole + 1;
constexpr int kMetadataRole = Qt::UserRole + 2;
constexpr int kArtworkSize = 192;

QString localized(settings::I18nManager* i18n, const QString& key) {
    return i18n ? i18n->trKey(key) : key;
}

QString tagValue(const QJsonObject& tags, const QString& key) {
    for (auto it = tags.constBegin(); it != tags.constEnd(); ++it) {
        if (it.key().compare(key, Qt::CaseInsensitive) == 0) {
            return it.value().toString();
        }
    }
    return {};
}
} // namespace

LibraryDialog::LibraryDialog(QStringList folders, QStringList supportedExtensions,
                             settings::I18nManager* i18n, QWidget* parent)
    : QDialog(parent), m_i18n(i18n), m_supportedExtensions(std::move(supportedExtensions)),
      m_model(new QStandardItemModel(this)), m_proxy(new QSortFilterProxyModel(this)),
      m_probeProcess(new QProcess(this)), m_artworkProcess(new QProcess(this)) {
    setObjectName(QStringLiteral("libraryDialog"));
    setWindowTitle(localized(m_i18n, QStringLiteral("library.title")));
    resize(940, 620);
    setMinimumSize(720, 480);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(18, 18, 18, 18);
    root->setSpacing(10);

    auto* folderRow = new QHBoxLayout();
    m_folderList = new QListWidget(this);
    m_folderList->setMaximumHeight(76);
    m_folderList->addItems(folders);
    auto* addFolderBtn = new QPushButton(this);
    addFolderBtn->setText(localized(m_i18n, QStringLiteral("library.add_folder")));
    auto* removeFolderBtn = new QPushButton(this);
    removeFolderBtn->setText(localized(m_i18n, QStringLiteral("library.remove_folder")));
    auto* scanBtn = new QPushButton(this);
    scanBtn->setText(localized(m_i18n, QStringLiteral("library.rescan")));
    folderRow->addWidget(m_folderList, 1);
    auto* folderActions = new QVBoxLayout();
    folderActions->addWidget(addFolderBtn);
    folderActions->addWidget(removeFolderBtn);
    folderActions->addWidget(scanBtn);
    folderRow->addLayout(folderActions);
    root->addLayout(folderRow);

    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setClearButtonEnabled(true);
    m_searchEdit->setPlaceholderText(localized(m_i18n, QStringLiteral("library.search")));
    root->addWidget(m_searchEdit);

    auto* content = new QHBoxLayout();
    m_table = new QTableView(this);
    m_model->setHorizontalHeaderLabels({localized(m_i18n, QStringLiteral("library.title_column")),
                                        localized(m_i18n, QStringLiteral("library.artist")),
                                        localized(m_i18n, QStringLiteral("library.album")),
                                        localized(m_i18n, QStringLiteral("library.duration"))});
    m_proxy->setSourceModel(m_model);
    m_proxy->setFilterCaseSensitivity(Qt::CaseInsensitive);
    m_proxy->setFilterKeyColumn(-1);
    m_table->setModel(m_proxy);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setSortingEnabled(true);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->verticalHeader()->hide();

    auto* details = new QWidget(this);
    details->setMinimumWidth(210);
    auto* detailsLayout = new QVBoxLayout(details);
    detailsLayout->setContentsMargins(8, 0, 0, 0);
    m_artworkLabel = new QLabel(details);
    m_artworkLabel->setObjectName(QStringLiteral("libraryArtwork"));
    m_artworkLabel->setFixedSize(kArtworkSize, kArtworkSize);
    m_artworkLabel->setAlignment(Qt::AlignCenter);
    m_artworkLabel->setText(QStringLiteral("♪"));
    m_artworkLabel->setStyleSheet(QStringLiteral(
        "background-color: rgba(18, 12, 32, 180); border: 1px solid rgba(192, 132, 252, 70); "
        "border-radius: 14px; font-size: 46px;"));
    m_metadataLabel =
        new QLabel(localized(m_i18n, QStringLiteral("library.select_track")), details);
    m_metadataLabel->setWordWrap(true);
    m_metadataLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    detailsLayout->addWidget(m_artworkLabel, 0, Qt::AlignHCenter);
    detailsLayout->addWidget(m_metadataLabel);
    detailsLayout->addStretch(1);
    content->addWidget(m_table, 1);
    content->addWidget(details);
    root->addLayout(content, 1);

    auto* footer = new QHBoxLayout();
    m_statusLabel = new QLabel(this);
    m_statusLabel->setObjectName(QStringLiteral("mutedSubtitle"));
    m_statusLabel->setText(localized(m_i18n, QStringLiteral("library.scan_hint")));
    auto* playBtn = new QPushButton(localized(m_i18n, QStringLiteral("library.play")), this);
    playBtn->setObjectName(QStringLiteral("primaryCta"));
    auto* closeBtn = new QPushButton(localized(m_i18n, QStringLiteral("common.close")), this);
    footer->addWidget(m_statusLabel, 1);
    footer->addWidget(playBtn);
    footer->addWidget(closeBtn);
    root->addLayout(footer);

    connect(addFolderBtn, &QPushButton::clicked, this, &LibraryDialog::addFolder);
    connect(removeFolderBtn, &QPushButton::clicked, this, [this]() {
        delete m_folderList->takeItem(m_folderList->currentRow());
        scanFolders();
    });
    connect(scanBtn, &QPushButton::clicked, this, &LibraryDialog::scanFolders);
    connect(m_searchEdit, &QLineEdit::textChanged, m_proxy,
            &QSortFilterProxyModel::setFilterFixedString);
    connect(m_table->selectionModel(), &QItemSelectionModel::currentRowChanged, this,
            [this](const QModelIndex& current) { updateSelection(current); });
    connect(m_table, &QTableView::doubleClicked, this, [this](const QModelIndex& index) {
        const QString path =
            m_model->item(m_proxy->mapToSource(index).row(), 0)->data(kPathRole).toString();
        if (!path.isEmpty()) {
            emit playRequested(path);
            accept();
        }
    });
    connect(playBtn, &QPushButton::clicked, this, [this]() {
        const QModelIndex current = m_table->currentIndex();
        if (!current.isValid()) {
            return;
        }
        const QString path =
            m_model->item(m_proxy->mapToSource(current).row(), 0)->data(kPathRole).toString();
        if (!path.isEmpty()) {
            emit playRequested(path);
            accept();
        }
    });
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
    connect(
        m_probeProcess, &QProcess::finished, this,
        [this](int exitCode, QProcess::ExitStatus exitStatus) {
            if (exitCode == 0 && exitStatus == QProcess::NormalExit) {
                const QJsonObject rootObj =
                    QJsonDocument::fromJson(m_probeProcess->readAllStandardOutput()).object();
                const QJsonObject format = rootObj.value(QStringLiteral("format")).toObject();
                const QJsonObject tags = format.value(QStringLiteral("tags")).toObject();
                const double duration =
                    format.value(QStringLiteral("duration")).toString().toDouble();
                const QString title = tagValue(tags, QStringLiteral("title"));
                const QString artist = tagValue(tags, QStringLiteral("artist"));
                const QString album = tagValue(tags, QStringLiteral("album"));
                QStandardItem* titleItem = m_titleItemsByPath.value(m_currentProbePath, nullptr);
                if (titleItem) {
                    const int row = titleItem->row();
                    if (!title.isEmpty()) {
                        titleItem->setText(title);
                    }
                    m_model->item(row, 1)->setText(artist);
                    m_model->item(row, 2)->setText(album);
                    m_model->item(row, 3)->setText(
                        duration > 0.0 ? playlist::PlaylistModel::formatDuration(duration)
                                       : QString());
                    titleItem->setData(QJsonDocument(QJsonObject{{QStringLiteral("title"), title},
                                                                 {QStringLiteral("artist"), artist},
                                                                 {QStringLiteral("album"), album}})
                                           .toJson(QJsonDocument::Compact),
                                       kMetadataRole);
                }
            }
            scanNextFile();
        });
    connect(m_probeProcess, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            m_statusLabel->setText(localized(m_i18n, QStringLiteral("library.probe_unavailable")));
        } else {
            m_statusLabel->setText(m_probeProcess->errorString());
        }
        scanNextFile();
    });
    connect(m_artworkProcess, &QProcess::finished, this,
            [this](int exitCode, QProcess::ExitStatus exitStatus) {
                if (exitCode == 0 && exitStatus == QProcess::NormalExit &&
                    QFileInfo::exists(m_artworkCachePath)) {
                    const QPixmap art(m_artworkCachePath);
                    if (!art.isNull()) {
                        m_artworkLabel->setPixmap(art.scaled(
                            m_artworkLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
                    }
                }
            });

    scanFolders();
}

QStringList LibraryDialog::folders() const {
    QStringList result;
    for (int i = 0; i < m_folderList->count(); ++i) {
        result.append(m_folderList->item(i)->text());
    }
    return result;
}

void LibraryDialog::addFolder() {
    const QString folder = QFileDialog::getExistingDirectory(
        this, localized(m_i18n, QStringLiteral("library.add_folder")));
    if (folder.isEmpty()) {
        return;
    }
    for (int i = 0; i < m_folderList->count(); ++i) {
        if (QDir::cleanPath(m_folderList->item(i)->text()) == QDir::cleanPath(folder)) {
            return;
        }
    }
    m_folderList->addItem(folder);
    scanFolders();
}

void LibraryDialog::scanFolders() {
    if (m_probeProcess->state() != QProcess::NotRunning) {
        m_probeProcess->kill();
    }
    m_model->removeRows(0, m_model->rowCount());
    m_scanQueue.clear();
    m_titleItemsByPath.clear();
    m_statusLabel->setText(localized(m_i18n, QStringLiteral("library.scan_hint")));
    QSet<QString> seen;
    for (const QString& folder : folders()) {
        if (!QFileInfo(folder).isDir()) {
            continue;
        }
        QDirIterator it(folder, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString path = it.next();
            const QString canonical = QFileInfo(path).canonicalFilePath();
            if (canonical.isEmpty() || seen.contains(canonical) ||
                !playlist::PlaylistManager::isSupportedMediaFile(canonical)) {
                continue;
            }
            seen.insert(canonical);
            const QString ext = QFileInfo(canonical).suffix().toLower();
            if (!m_supportedExtensions.contains(ext)) {
                continue;
            }
            auto* title = new QStandardItem(QFileInfo(canonical).completeBaseName());
            title->setData(canonical, kPathRole);
            m_model->appendRow(QList<QStandardItem*>{title, new QStandardItem(),
                                                     new QStandardItem(), new QStandardItem()});
            m_titleItemsByPath.insert(canonical, title);
            m_scanQueue.append(canonical);
        }
    }
    scanNextFile();
}

void LibraryDialog::scanNextFile() {
    if (m_probeProcess->state() != QProcess::NotRunning || m_scanQueue.isEmpty()) {
        return;
    }
    m_currentProbePath = m_scanQueue.takeFirst();
    m_probeProcess->start(QStringLiteral("ffprobe"),
                          {QStringLiteral("-v"), QStringLiteral("error"),
                           QStringLiteral("-show_entries"),
                           QStringLiteral("format=duration:format_tags=title,artist,album"),
                           QStringLiteral("-of"), QStringLiteral("json"), m_currentProbePath});
}

void LibraryDialog::updateSelection(const QModelIndex& proxyIndex) {
    if (!proxyIndex.isValid()) {
        return;
    }
    const int row = m_proxy->mapToSource(proxyIndex).row();
    const auto* titleItem = m_model->item(row, 0);
    const QString path = titleItem->data(kPathRole).toString();
    const QJsonObject metadata =
        QJsonDocument::fromJson(titleItem->data(kMetadataRole).toByteArray()).object();
    const QString metadataText =
        QStringLiteral("%1\n\n%2\n%3\n%4")
            .arg(titleItem->text(), metadata.value(QStringLiteral("artist")).toString(),
                 metadata.value(QStringLiteral("album")).toString(), path);
    m_metadataLabel->setText(metadataText);
    loadArtwork(path);
}

void LibraryDialog::loadArtwork(const QString& path) {
    m_artworkLabel->setPixmap(QPixmap());
    m_artworkLabel->setText(QStringLiteral("♪"));
    const QFileInfo media(path);
    const QStringList names{QStringLiteral("cover.jpg"), QStringLiteral("cover.png"),
                            QStringLiteral("folder.jpg"), QStringLiteral("front.jpg"),
                            QStringLiteral("album.jpg")};
    for (const QString& name : names) {
        const QString candidate = media.dir().filePath(name);
        if (QFileInfo::exists(candidate)) {
            const QPixmap art(candidate);
            if (!art.isNull()) {
                m_artworkLabel->setPixmap(art.scaled(m_artworkLabel->size(), Qt::KeepAspectRatio,
                                                     Qt::SmoothTransformation));
                return;
            }
        }
    }

    const QString cacheDir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation) +
                             QStringLiteral("/library-art");
    if (!QDir().mkpath(cacheDir)) {
        return;
    }
    const QByteArray hash =
        QCryptographicHash::hash(path.toUtf8(), QCryptographicHash::Sha256).toHex().left(24);
    m_artworkCachePath =
        QDir(cacheDir).filePath(QString::fromLatin1(hash) + QStringLiteral(".jpg"));
    if (QFileInfo::exists(m_artworkCachePath)) {
        const QPixmap art(m_artworkCachePath);
        if (!art.isNull()) {
            m_artworkLabel->setPixmap(
                art.scaled(m_artworkLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
            return;
        }
    }
    if (m_artworkProcess->state() != QProcess::NotRunning) {
        m_artworkProcess->kill();
    }
    m_artworkProcess->start(QStringLiteral("ffmpeg"),
                            {QStringLiteral("-v"), QStringLiteral("error"), QStringLiteral("-y"),
                             QStringLiteral("-i"), path, QStringLiteral("-map"),
                             QStringLiteral("0:v:0"), QStringLiteral("-frames:v"),
                             QStringLiteral("1"), m_artworkCachePath});
}

} // namespace memi::ui
