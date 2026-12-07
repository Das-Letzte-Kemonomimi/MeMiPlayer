#include "playlist/PlaylistManager.h"

#include "playlist/PlaylistParser.h"

#include <QDirIterator>
#include <QFileInfo>
#include <QRandomGenerator>

#include <algorithm>
#include <numeric>

namespace memi::playlist {

PlaylistManager::PlaylistManager(QObject* parent)
    : QObject(parent), m_model(new PlaylistModel(this)) {}

QStringList PlaylistManager::supportedMediaExtensions() {
    return {
        QStringLiteral("mp4"),  QStringLiteral("mkv"),  QStringLiteral("avi"),
        QStringLiteral("mov"),  QStringLiteral("webm"), QStringLiteral("flv"),
        QStringLiteral("ts"),   QStringLiteral("m2ts"), QStringLiteral("mpg"),
        QStringLiteral("mpeg"), QStringLiteral("wmv"),  QStringLiteral("m4v"),
        QStringLiteral("3gp"),  QStringLiteral("ogv"),  QStringLiteral("vob"),
        QStringLiteral("divx"), QStringLiteral("mp3"),  QStringLiteral("aac"),
        QStringLiteral("flac"), QStringLiteral("ogg"),  QStringLiteral("opus"),
        QStringLiteral("wav"),  QStringLiteral("wma"),  QStringLiteral("m4a"),
        QStringLiteral("alac"), QStringLiteral("ac3"),  QStringLiteral("dts"),
        QStringLiteral("mka"),  QStringLiteral("wv"),   QStringLiteral("aiff"),
    };
}

bool PlaylistManager::isSupportedMediaFile(const QString& filePath) {
    const QString ext = QFileInfo(filePath).suffix().toLower();
    return supportedMediaExtensions().contains(ext);
}

void PlaylistManager::setRepeatMode(RepeatMode mode) {
    if (m_repeatMode != mode) {
        m_repeatMode = mode;
        emit repeatModeChanged(m_repeatMode);
    }
}

RepeatMode PlaylistManager::cycleRepeatMode() {
    switch (m_repeatMode) {
    case RepeatMode::Off:
        setRepeatMode(RepeatMode::All);
        break;
    case RepeatMode::All:
        setRepeatMode(RepeatMode::One);
        break;
    case RepeatMode::One:
        setRepeatMode(RepeatMode::Off);
        break;
    }
    return m_repeatMode;
}

void PlaylistManager::setShuffleEnabled(bool enabled) {
    if (m_shuffle == enabled) {
        return;
    }
    m_shuffle = enabled;
    rebuildShuffleOrder();
    emit shuffleChanged(m_shuffle);
}

void PlaylistManager::rebuildShuffleOrder() {
    m_shuffleOrder.clear();
    const int n = m_model->rowCount();
    if (!m_shuffle || n <= 0) {
        return;
    }

    m_shuffleOrder.resize(n);
    std::iota(m_shuffleOrder.begin(), m_shuffleOrder.end(), 0);
    std::shuffle(m_shuffleOrder.begin(), m_shuffleOrder.end(), *QRandomGenerator::global());

    const int cur = m_model->currentIndex();
    if (cur >= 0 && cur < n) {
        const int pos = m_shuffleOrder.indexOf(cur);
        if (pos > 0) {
            std::swap(m_shuffleOrder[0], m_shuffleOrder[pos]);
        }
    }
}

int PlaylistManager::addSources(const QStringList& sources, bool playFirstAdded) {
    QList<MediaItem> toAdd;
    for (const QString& src : sources) {
        if (src.trimmed().isEmpty()) {
            continue;
        }
        const QFileInfo fi(src);
        if (fi.exists() && fi.isDir()) {
            QStringList dirFiles;
            QDirIterator it(src, QDir::Files, QDirIterator::Subdirectories);
            while (it.hasNext()) {
                const QString f = it.next();
                if (isSupportedMediaFile(f)) {
                    dirFiles.push_back(f);
                }
            }
            dirFiles.sort(Qt::CaseInsensitive);
            for (const QString& f : dirFiles) {
                toAdd.push_back(MediaItem::fromSource(f));
            }
        } else if (fi.exists() && PlaylistParser::isPlaylistExtension(src)) {
            toAdd.append(PlaylistParser::parseFile(src));
        } else {
            toAdd.push_back(MediaItem::fromSource(src));
        }
    }

    if (toAdd.isEmpty()) {
        return 0;
    }

    const int firstIdx = m_model->rowCount();
    m_model->appendItems(toAdd);
    rebuildShuffleOrder();
    emit playlistModified();

    if (playFirstAdded) {
        selectIndex(firstIdx);
    }
    return toAdd.size();
}

int PlaylistManager::enqueueNext(const QString& source) {
    if (source.trimmed().isEmpty()) {
        return -1;
    }
    const int insertPos =
        (m_model->currentIndex() >= 0) ? (m_model->currentIndex() + 1) : m_model->rowCount();
    m_model->insertItem(insertPos, MediaItem::fromSource(source));
    rebuildShuffleOrder();
    emit playlistModified();
    return insertPos;
}

void PlaylistManager::removeAt(int index) {
    m_model->removeAt(index);
    rebuildShuffleOrder();
    emit playlistModified();
}

bool PlaylistManager::moveItem(int fromIndex, int toIndex) {
    const bool ok = m_model->moveItem(fromIndex, toIndex);
    if (ok) {
        rebuildShuffleOrder();
        emit playlistModified();
    }
    return ok;
}

void PlaylistManager::clear() {
    m_model->clear();
    m_shuffleOrder.clear();
    emit playlistModified();
}

int PlaylistManager::selectIndex(int index) {
    if (index < 0 || index >= m_model->rowCount()) {
        return -1;
    }
    m_model->setCurrentIndex(index);
    emit currentItemChanged(index, m_model->itemAt(index));
    return index;
}

int PlaylistManager::nextIndex(bool autoAdvance) {
    const int n = m_model->rowCount();
    if (n <= 0) {
        return -1;
    }

    const int cur = m_model->currentIndex();
    if (autoAdvance && m_repeatMode == RepeatMode::One && cur >= 0) {
        return selectIndex(cur);
    }

    if (m_shuffle) {
        if (m_shuffleOrder.size() != n) {
            rebuildShuffleOrder();
        }
        const int pos = m_shuffleOrder.indexOf(cur);
        if (pos + 1 < m_shuffleOrder.size()) {
            return selectIndex(m_shuffleOrder[pos + 1]);
        }
        if (m_repeatMode == RepeatMode::All) {
            rebuildShuffleOrder();
            return selectIndex(m_shuffleOrder.first());
        }
        return -1;
    }

    if (cur < 0) {
        return selectIndex(0);
    }
    if (cur + 1 < n) {
        return selectIndex(cur + 1);
    }
    if (m_repeatMode == RepeatMode::All) {
        return selectIndex(0);
    }
    return -1;
}

int PlaylistManager::previousIndex() {
    const int n = m_model->rowCount();
    if (n <= 0) {
        return -1;
    }

    const int cur = m_model->currentIndex();
    if (m_shuffle) {
        if (m_shuffleOrder.size() != n) {
            rebuildShuffleOrder();
        }
        const int pos = m_shuffleOrder.indexOf(cur);
        if (pos > 0) {
            return selectIndex(m_shuffleOrder[pos - 1]);
        }
        if (m_repeatMode == RepeatMode::All) {
            return selectIndex(m_shuffleOrder.last());
        }
        return -1;
    }

    if (cur <= 0) {
        return (m_repeatMode == RepeatMode::All) ? selectIndex(n - 1) : selectIndex(0);
    }
    return selectIndex(cur - 1);
}

bool PlaylistManager::loadPlaylistFile(const QString& filePath, bool replaceExisting,
                                       QString* errorOut) {
    const QList<MediaItem> items = PlaylistParser::parseFile(filePath, errorOut);
    if (items.isEmpty()) {
        return false;
    }
    if (replaceExisting) {
        m_model->setItems(items);
    } else {
        m_model->appendItems(items);
    }
    rebuildShuffleOrder();
    emit playlistModified();
    return true;
}

bool PlaylistManager::savePlaylistFile(const QString& filePath, QString* errorOut) const {
    return PlaylistParser::writeFile(filePath, m_model->items(), PlaylistFormat::Auto, errorOut);
}

} // namespace memi::playlist
