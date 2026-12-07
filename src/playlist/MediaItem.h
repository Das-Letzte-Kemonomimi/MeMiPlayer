#pragma once

#include <QFileInfo>
#include <QString>
#include <QUrl>

namespace memi::playlist {

struct MediaItem {
    QString source;
    QString title;
    double durationSeconds = -1.0;
    bool isNetworkStream = false;

    static MediaItem fromSource(const QString& src, const QString& customTitle = {},
                                double durationSec = -1.0) {
        MediaItem item;
        item.source = src;
        item.durationSeconds = durationSec;
        const QUrl url = QUrl::fromUserInput(src);
        item.isNetworkStream = !url.scheme().isEmpty() && url.scheme() != QStringLiteral("file") &&
                               src.contains(QStringLiteral("://"));
        if (!customTitle.isEmpty()) {
            item.title = customTitle;
        } else if (item.isNetworkStream) {
            item.title = src;
        } else {
            item.title = QFileInfo(src).fileName();
            if (item.title.isEmpty()) {
                item.title = src;
            }
        }
        return item;
    }
};

} // namespace memi::playlist
