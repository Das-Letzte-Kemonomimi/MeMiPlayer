#include "ui/YouTubeSearchDialog.h"

#include "playlist/PlaylistModel.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QStandardPaths>
#include <QStringList>
#include <QVBoxLayout>

namespace memi::ui {

YouTubeSearchDialog::YouTubeSearchDialog(int initialMaxHeight, settings::I18nManager* i18n,
                                         QWidget* parent)
    : QDialog(parent), m_i18n(i18n) {
    setWindowTitle(m_i18n->trKey(QStringLiteral("youtube.title")));
    setMinimumSize(620, 420);
    resize(760, 560);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(20, 18, 20, 16);
    root->setSpacing(12);

    auto* searchRow = new QHBoxLayout();
    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText(m_i18n->trKey(QStringLiteral("youtube.search_placeholder")));
    m_searchButton = new QPushButton(m_i18n->trKey(QStringLiteral("youtube.search")), this);
    searchRow->addWidget(m_searchEdit, 1);
    searchRow->addWidget(m_searchButton);
    root->addLayout(searchRow);

    m_qualityCombo = new QComboBox(this);
    m_qualityCombo->addItem(m_i18n->trKey(QStringLiteral("youtube.quality_best")), 0);
    m_qualityCombo->addItem(QStringLiteral("2160p (4K)"), 2160);
    m_qualityCombo->addItem(QStringLiteral("1080p (Full HD)"), 1080);
    m_qualityCombo->addItem(QStringLiteral("720p (HD)"), 720);
    m_qualityCombo->addItem(QStringLiteral("480p"), 480);
    int qualityIndex = m_qualityCombo->findData(initialMaxHeight);
    if (qualityIndex < 0 || initialMaxHeight == 1) {
        qualityIndex = m_qualityCombo->findData(1080);
    }
    m_qualityCombo->setCurrentIndex(qualityIndex >= 0 ? qualityIndex : 0);
    root->addWidget(m_qualityCombo);

    m_resultsList = new QListWidget(this);
    m_resultsList->setSelectionMode(QAbstractItemView::SingleSelection);
    root->addWidget(m_resultsList, 1);

    auto* actionRow = new QHBoxLayout();
    m_playButton = new QPushButton(m_i18n->trKey(QStringLiteral("youtube.play")), this);
    m_queueButton = new QPushButton(m_i18n->trKey(QStringLiteral("youtube.queue")), this);
    m_playButton->setEnabled(false);
    m_queueButton->setEnabled(false);
    actionRow->addWidget(m_playButton);
    actionRow->addWidget(m_queueButton);
    actionRow->addStretch(1);
    auto* closeButtons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    closeButtons->button(QDialogButtonBox::Close)
        ->setText(m_i18n->trKey(QStringLiteral("common.close")));
    actionRow->addWidget(closeButtons);
    root->addLayout(actionRow);

    m_statusLabel = new QLabel(this);
    m_statusLabel->setWordWrap(true);
    m_statusLabel->setObjectName(QStringLiteral("mutedSubtitle"));
    root->insertWidget(root->count() - 1, m_statusLabel);

    connect(m_searchButton, &QPushButton::clicked, this, [this]() { search(); });
    connect(m_searchEdit, &QLineEdit::returnPressed, this, [this]() { search(); });
    connect(m_resultsList, &QListWidget::itemSelectionChanged, this, [this]() {
        const bool selected = m_resultsList->currentItem() != nullptr;
        m_playButton->setEnabled(selected);
        m_queueButton->setEnabled(selected);
    });
    connect(m_resultsList, &QListWidget::itemDoubleClicked, this,
            [this]() { requestSelectedMedia(false); });
    connect(m_playButton, &QPushButton::clicked, this, [this]() { requestSelectedMedia(false); });
    connect(m_queueButton, &QPushButton::clicked, this, [this]() { requestSelectedMedia(true); });
    connect(closeButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(&m_process, &QProcess::finished, this, &YouTubeSearchDialog::processSearchResults);
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            m_searchButton->setEnabled(true);
            showStatus(m_i18n->trKey(QStringLiteral("youtube.ytdlp_missing")), true);
        }
    });

    if (QStandardPaths::findExecutable(QStringLiteral("yt-dlp")).isEmpty()) {
        m_searchButton->setEnabled(false);
        showStatus(m_i18n->trKey(QStringLiteral("youtube.ytdlp_missing")), true);
    }
}

void YouTubeSearchDialog::search() {
    const QString query = m_searchEdit->text().trimmed();
    if (query.isEmpty() || m_process.state() != QProcess::NotRunning) {
        return;
    }
    const QString executable = QStandardPaths::findExecutable(QStringLiteral("yt-dlp"));
    if (executable.isEmpty()) {
        showStatus(m_i18n->trKey(QStringLiteral("youtube.ytdlp_missing")), true);
        return;
    }

    m_resultsList->clear();
    m_playButton->setEnabled(false);
    m_queueButton->setEnabled(false);
    m_searchButton->setEnabled(false);
    showStatus(m_i18n->trKey(QStringLiteral("youtube.searching")));
    m_process.setProgram(executable);
    m_process.setArguments({QStringLiteral("--no-warnings"), QStringLiteral("--flat-playlist"),
                            QStringLiteral("--dump-single-json"), QStringLiteral("--playlist-end"),
                            QStringLiteral("20"), QStringLiteral("ytsearch20:%1").arg(query)});
    m_process.start();
}

void YouTubeSearchDialog::processSearchResults(int exitCode, QProcess::ExitStatus exitStatus) {
    m_searchButton->setEnabled(true);
    if (exitStatus != QProcess::NormalExit || exitCode != 0) {
        const QString details = QString::fromUtf8(m_process.readAllStandardError()).trimmed();
        showStatus(details.isEmpty() ? m_i18n->trKey(QStringLiteral("youtube.search_failed"))
                                     : m_i18n->trKey(QStringLiteral("youtube.search_failed_detail"))
                                           .arg(details.left(300)),
                   true);
        return;
    }

    const QJsonDocument document = QJsonDocument::fromJson(m_process.readAllStandardOutput());
    if (!document.isObject()) {
        showStatus(m_i18n->trKey(QStringLiteral("youtube.invalid_response")), true);
        return;
    }

    const QJsonArray entries = document.object().value(QStringLiteral("entries")).toArray();
    for (const QJsonValue& value : entries) {
        const QJsonObject entry = value.toObject();
        const QString id = entry.value(QStringLiteral("id")).toString();
        const QString title = entry.value(QStringLiteral("title")).toString().trimmed();
        if (id.isEmpty() || title.isEmpty()) {
            continue;
        }

        QString source = entry.value(QStringLiteral("webpage_url")).toString();
        if (source.isEmpty()) {
            source = QStringLiteral("https://www.youtube.com/watch?v=%1").arg(id);
        }
        QStringList details;
        const QString channel = entry.value(QStringLiteral("channel")).toString();
        if (!channel.isEmpty()) {
            details.push_back(channel);
        }
        const qint64 duration =
            static_cast<qint64>(entry.value(QStringLiteral("duration")).toDouble());
        const QString formattedDuration = playlist::PlaylistModel::formatDuration(duration);
        if (!formattedDuration.isEmpty()) {
            details.push_back(formattedDuration);
        }

        auto* item = new QListWidgetItem(title, m_resultsList);
        item->setData(Qt::UserRole, source);
        item->setData(Qt::UserRole + 1, title);
        if (!details.isEmpty()) {
            item->setToolTip(details.join(QStringLiteral(" · ")));
        }
    }

    showStatus(m_resultsList->count() == 0
                   ? m_i18n->trKey(QStringLiteral("youtube.no_results"))
                   : m_i18n->trKey(QStringLiteral("youtube.results_ready")));
}

void YouTubeSearchDialog::requestSelectedMedia(bool enqueue) {
    const QListWidgetItem* item = m_resultsList->currentItem();
    if (!item) {
        return;
    }
    emit mediaRequested(item->data(Qt::UserRole).toString(),
                        item->data(Qt::UserRole + 1).toString(), enqueue,
                        m_qualityCombo->currentData().toInt());
}

void YouTubeSearchDialog::showStatus(const QString& text, bool isError) {
    m_statusLabel->setText(text);
    m_statusLabel->setStyleSheet(isError ? QStringLiteral("color: #fb7185;") : QString{});
}

} // namespace memi::ui
