#include "playlist/PlaylistManager.h"

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QRandomGenerator>

#include <algorithm>
#include <numeric>

namespace memi::playlist {

PlaylistManager::PlaylistManager(QObject* parent)
    : QObject(parent), m_model(new PlaylistModel(this)) {
    connect(m_model, &PlaylistModel::itemsReordered, this, [this]() {
        rebuildShuffleOrder();
        emit playlistModified();
    });
}

QStringList PlaylistManager::supportedMediaExtensions() {
    return {
        // Video & containers
        QStringLiteral("mp4"),
        QStringLiteral("m4v"),
        QStringLiteral("mkv"),
        QStringLiteral("mk3d"),
        QStringLiteral("webm"),
        QStringLiteral("avi"),
        QStringLiteral("divx"),
        QStringLiteral("xvid"),
        QStringLiteral("mov"),
        QStringLiteral("qt"),
        QStringLiteral("flv"),
        QStringLiteral("f4v"),
        QStringLiteral("ts"),
        QStringLiteral("m2ts"),
        QStringLiteral("mts"),
        QStringLiteral("m2t"),
        QStringLiteral("tp"),
        QStringLiteral("trp"),
        QStringLiteral("mpg"),
        QStringLiteral("mpeg"),
        QStringLiteral("mpe"),
        QStringLiteral("m1v"),
        QStringLiteral("m2v"),
        QStringLiteral("mpv"),
        QStringLiteral("vob"),
        QStringLiteral("evo"),
        QStringLiteral("ifo"),
        QStringLiteral("iso"),
        QStringLiteral("wmv"),
        QStringLiteral("asf"),
        QStringLiteral("rm"),
        QStringLiteral("rmvb"),
        QStringLiteral("rv"),
        QStringLiteral("ogv"),
        QStringLiteral("ogm"),
        QStringLiteral("ogx"),
        QStringLiteral("3gp"),
        QStringLiteral("3g2"),
        QStringLiteral("3gpp"),
        QStringLiteral("nut"),
        QStringLiteral("y4m"),
        QStringLiteral("ivf"),
        QStringLiteral("bik"),
        QStringLiteral("bk2"),
        QStringLiteral("smk"),
        QStringLiteral("nsv"),
        QStringLiteral("wtv"),
        QStringLiteral("dvr-ms"),
        QStringLiteral("mxf"),
        QStringLiteral("gxf"),
        QStringLiteral("lxf"),
        QStringLiteral("roq"),
        QStringLiteral("thp"),
        QStringLiteral("dv"),
        QStringLiteral("dif"),
        QStringLiteral("swf"),
        QStringLiteral("mjpeg"),
        QStringLiteral("mjpg"),
        QStringLiteral("h264"),
        QStringLiteral("264"),
        QStringLiteral("h265"),
        QStringLiteral("265"),
        QStringLiteral("hevc"),
        QStringLiteral("av1"),
        QStringLiteral("obu"),
        // Animated / still image media
        QStringLiteral("gif"),
        QStringLiteral("apng"),
        QStringLiteral("webp"),
        QStringLiteral("avif"),
        QStringLiteral("jxl"),
        // Audio: lossy, lossless, surround, pro, DSD, tracker/chiptune
        QStringLiteral("mp3"),
        QStringLiteral("mp2"),
        QStringLiteral("mp1"),
        QStringLiteral("mpa"),
        QStringLiteral("aac"),
        QStringLiteral("adts"),
        QStringLiteral("m4a"),
        QStringLiteral("m4b"),
        QStringLiteral("m4p"),
        QStringLiteral("m4r"),
        QStringLiteral("flac"),
        QStringLiteral("oga"),
        QStringLiteral("ogg"),
        QStringLiteral("opus"),
        QStringLiteral("spx"),
        QStringLiteral("wav"),
        QStringLiteral("wave"),
        QStringLiteral("w64"),
        QStringLiteral("rf64"),
        QStringLiteral("bwf"),
        QStringLiteral("wma"),
        QStringLiteral("alac"),
        QStringLiteral("aiff"),
        QStringLiteral("aif"),
        QStringLiteral("aifc"),
        QStringLiteral("caf"),
        QStringLiteral("au"),
        QStringLiteral("snd"),
        QStringLiteral("ac3"),
        QStringLiteral("eac3"),
        QStringLiteral("ec3"),
        QStringLiteral("ac4"),
        QStringLiteral("dts"),
        QStringLiteral("dtshd"),
        QStringLiteral("dtsma"),
        QStringLiteral("mlp"),
        QStringLiteral("thd"),
        QStringLiteral("truehd"),
        QStringLiteral("mka"),
        QStringLiteral("ape"),
        QStringLiteral("mac"),
        QStringLiteral("wv"),
        QStringLiteral("wvc"),
        QStringLiteral("tta"),
        QStringLiteral("tak"),
        QStringLiteral("ofr"),
        QStringLiteral("ofs"),
        QStringLiteral("mpc"),
        QStringLiteral("mp+"),
        QStringLiteral("mpp"),
        QStringLiteral("dsf"),
        QStringLiteral("dff"),
        QStringLiteral("dsd"),
        QStringLiteral("amr"),
        QStringLiteral("awb"),
        QStringLiteral("gsm"),
        QStringLiteral("ra"),
        QStringLiteral("ram"),
        QStringLiteral("voc"),
        QStringLiteral("adx"),
        QStringLiteral("oma"),
        QStringLiteral("aa3"),
        QStringLiteral("at3"),
        QStringLiteral("mod"),
        QStringLiteral("xm"),
        QStringLiteral("s3m"),
        QStringLiteral("it"),
        QStringLiteral("669"),
        QStringLiteral("mtm"),
        QStringLiteral("umx"),
        QStringLiteral("med"),
        QStringLiteral("okt"),
        QStringLiteral("far"),
        QStringLiteral("ult"),
        QStringLiteral("stm"),
        QStringLiteral("mid"),
        QStringLiteral("midi"),
        QStringLiteral("kar"),
        QStringLiteral("sid"),
        QStringLiteral("spc"),
        QStringLiteral("nsf"),
        QStringLiteral("nsfe"),
        QStringLiteral("gbs"),
        QStringLiteral("vgm"),
        QStringLiteral("vgz"),
        QStringLiteral("gym"),
        QStringLiteral("psf"),
        QStringLiteral("psf2"),
        QStringLiteral("brstm"),
        QStringLiteral("bcstm"),
        QStringLiteral("bfstm"),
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

int PlaylistManager::addSources(const QStringList& sources, AddBehavior behavior) {
    QList<MediaItem> toAdd;
    for (const QString& src : sources) {
        if (src.trimmed().isEmpty()) {
            continue;
        }
        const QFileInfo fi(src);
        if (fi.exists() && fi.isDir()) {
            const QDir dir(src);
            if (dir.exists(QStringLiteral("BDMV")) || dir.exists(QStringLiteral("VIDEO_TS")) ||
                dir.dirName().compare(QStringLiteral("VIDEO_TS"), Qt::CaseInsensitive) == 0) {
                toAdd.push_back(MediaItem::fromSource(src, dir.dirName()));
                continue;
            }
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
            toAdd.append(PlaylistParser::parseFile(src).items);
        } else {
            toAdd.push_back(MediaItem::fromSource(src));
        }
    }

    if (toAdd.isEmpty()) {
        return 0;
    }

    return addMediaItems(toAdd, behavior);
}

int PlaylistManager::addMediaItems(const QList<MediaItem>& items, AddBehavior behavior) {
    if (items.isEmpty()) {
        return 0;
    }

    const int firstIdx = m_model->rowCount();
    m_model->appendItems(items);
    rebuildShuffleOrder();
    emit playlistModified();

    if (behavior == AddBehavior::PlayFirstAdded) {
        selectIndex(firstIdx);
    }
    return static_cast<int>(items.size());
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

int PlaylistManager::peekNextIndex(AdvanceReason reason) const {
    const int n = m_model->rowCount();
    if (n <= 0) {
        return -1;
    }

    const int cur = m_model->currentIndex();
    if (reason == AdvanceReason::AutoEndOfFile && m_repeatMode == RepeatMode::One && cur >= 0) {
        return cur;
    }

    if (m_shuffle) {
        if (m_shuffleOrder.size() != n) {
            return -1;
        }
        const int pos = m_shuffleOrder.indexOf(cur);
        if (pos >= 0 && pos + 1 < m_shuffleOrder.size()) {
            return m_shuffleOrder[pos + 1];
        }
        if (m_repeatMode == RepeatMode::All && !m_shuffleOrder.isEmpty()) {
            return m_shuffleOrder.first();
        }
        return -1;
    }

    if (cur < 0) {
        return 0;
    }
    if (cur + 1 < n) {
        return cur + 1;
    }
    if (m_repeatMode == RepeatMode::All) {
        return 0;
    }
    return -1;
}

int PlaylistManager::nextIndex(AdvanceReason reason) {
    const int n = m_model->rowCount();
    if (n <= 0) {
        return -1;
    }

    const int cur = m_model->currentIndex();
    if (reason == AdvanceReason::AutoEndOfFile && m_repeatMode == RepeatMode::One && cur >= 0) {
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

PlaylistWriteResult PlaylistManager::loadPlaylistFile(const QString& filePath, LoadMode mode) {
    const PlaylistParseResult parsed = PlaylistParser::parseFile(filePath);
    if (!parsed.isOk()) {
        return {.ok = false, .error = parsed.error};
    }
    if (parsed.items.isEmpty()) {
        return {.ok = false, .error = QStringLiteral("Playlist is empty.")};
    }
    if (mode == LoadMode::Replace) {
        m_model->setItems(parsed.items);
    } else {
        m_model->appendItems(parsed.items);
    }
    rebuildShuffleOrder();
    emit playlistModified();
    return {.ok = true, .error = {}};
}

PlaylistWriteResult PlaylistManager::savePlaylistFile(const QString& filePath) const {
    return PlaylistParser::writeFile(filePath, m_model->items(), PlaylistFormat::Auto);
}

} // namespace memi::playlist
