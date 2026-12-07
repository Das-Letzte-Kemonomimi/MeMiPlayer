#include "playlist/PlaylistModel.h"

#include <QFont>

#include <algorithm>
#include <cmath>

namespace memi::playlist {

PlaylistModel::PlaylistModel(QObject* parent) : QAbstractListModel(parent) {}

int PlaylistModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(m_items.size());
}

QVariant PlaylistModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.size()) {
        return {};
    }

    const MediaItem& item = m_items[index.row()];
    switch (role) {
    case Qt::DisplayRole: {
        const QString prefix =
            (index.row() == m_currentIndex) ? QStringLiteral("▶ ") : QStringLiteral("");
        const QString dur = formatDuration(item.durationSeconds);
        return dur.isEmpty() ? QStringLiteral("%1%2").arg(prefix, item.title)
                             : QStringLiteral("%1%2  [%3]").arg(prefix, item.title, dur);
    }
    case Qt::ToolTipRole:
        return item.source;
    case Qt::FontRole: {
        QFont f;
        if (index.row() == m_currentIndex) {
            f.setBold(true);
        }
        return f;
    }
    case SourceRole:
        return item.source;
    case TitleRole:
        return item.title;
    case DurationRole:
        return item.durationSeconds;
    case IsCurrentRole:
        return index.row() == m_currentIndex;
    default:
        return {};
    }
}

void PlaylistModel::setItems(const QList<MediaItem>& items) {
    beginResetModel();
    m_items = items;
    m_currentIndex = m_items.isEmpty()
                         ? -1
                         : (std::clamp)(m_currentIndex, 0, static_cast<int>(m_items.size()) - 1);
    endResetModel();
}

void PlaylistModel::appendItems(const QList<MediaItem>& items) {
    if (items.isEmpty()) {
        return;
    }
    const int first = static_cast<int>(m_items.size());
    const int last = first + static_cast<int>(items.size()) - 1;
    beginInsertRows(QModelIndex(), first, last);
    m_items.append(items);
    endInsertRows();
}

void PlaylistModel::insertItem(int index, const MediaItem& item) {
    const int clamped = (std::clamp)(index, 0, static_cast<int>(m_items.size()));
    beginInsertRows(QModelIndex(), clamped, clamped);
    m_items.insert(clamped, item);
    if (m_currentIndex >= clamped) {
        ++m_currentIndex;
    }
    endInsertRows();
}

void PlaylistModel::removeAt(int index) {
    if (index < 0 || index >= m_items.size()) {
        return;
    }
    beginRemoveRows(QModelIndex(), index, index);
    m_items.removeAt(index);
    if (m_items.isEmpty()) {
        m_currentIndex = -1;
    } else if (m_currentIndex == index) {
        m_currentIndex = (std::min)(index, static_cast<int>(m_items.size()) - 1);
    } else if (m_currentIndex > index) {
        --m_currentIndex;
    }
    endRemoveRows();
}

bool PlaylistModel::moveItem(int fromIndex, int toIndex) {
    if (fromIndex < 0 || fromIndex >= m_items.size() || toIndex < 0 || toIndex >= m_items.size() ||
        fromIndex == toIndex) {
        return false;
    }

    const int destRow = (toIndex > fromIndex) ? toIndex + 1 : toIndex;
    if (!beginMoveRows(QModelIndex(), fromIndex, fromIndex, QModelIndex(), destRow)) {
        return false;
    }

    const MediaItem item = m_items.takeAt(fromIndex);
    m_items.insert(toIndex, item);

    if (m_currentIndex == fromIndex) {
        m_currentIndex = toIndex;
    } else if (fromIndex < m_currentIndex && toIndex >= m_currentIndex) {
        --m_currentIndex;
    } else if (fromIndex > m_currentIndex && toIndex <= m_currentIndex) {
        ++m_currentIndex;
    }

    endMoveRows();
    return true;
}

void PlaylistModel::clear() {
    beginResetModel();
    m_items.clear();
    m_currentIndex = -1;
    endResetModel();
}

void PlaylistModel::setCurrentIndex(int index) {
    const int prev = m_currentIndex;
    m_currentIndex = (index >= 0 && index < m_items.size()) ? index : -1;
    if (prev >= 0 && prev < m_items.size()) {
        emit dataChanged(this->index(prev), this->index(prev));
    }
    if (m_currentIndex >= 0 && m_currentIndex < m_items.size()) {
        emit dataChanged(this->index(m_currentIndex), this->index(m_currentIndex));
    }
}

void PlaylistModel::updateDuration(int index, double seconds) {
    if (index < 0 || index >= m_items.size() || seconds <= 0.0) {
        return;
    }
    m_items[index].durationSeconds = seconds;
    emit dataChanged(this->index(index), this->index(index));
}

MediaItem PlaylistModel::itemAt(int index) const {
    if (index < 0 || index >= m_items.size()) {
        return {};
    }
    return m_items[index];
}

QString PlaylistModel::formatDuration(double seconds) {
    if (seconds <= 0.0 || std::isnan(seconds) || std::isinf(seconds)) {
        return {};
    }
    const qint64 total = static_cast<qint64>(std::floor(seconds));
    const qint64 h = total / 3600;
    const qint64 m = (total % 3600) / 60;
    const qint64 s = total % 60;
    if (h > 0) {
        return QStringLiteral("%1:%2:%3")
            .arg(h)
            .arg(m, 2, 10, QLatin1Char('0'))
            .arg(s, 2, 10, QLatin1Char('0'));
    }
    return QStringLiteral("%1:%2").arg(m, 2, 10, QLatin1Char('0')).arg(s, 2, 10, QLatin1Char('0'));
}

} // namespace memi::playlist
