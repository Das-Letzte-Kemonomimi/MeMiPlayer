#pragma once

#include <QUrl>
#include <QUrlQuery>

namespace memi::app {

[[nodiscard]] inline bool sourceContainsCredentials(const QString& source) {
    const QUrl url = QUrl::fromUserInput(source);
    if (!url.userName().isEmpty() || !url.password().isEmpty()) {
        return true;
    }
    if (url.scheme() != QStringLiteral("http") && url.scheme() != QStringLiteral("https")) {
        return false;
    }

    const bool isNavidromeStream =
        url.path().endsWith(QStringLiteral("/rest/stream.view"), Qt::CaseInsensitive);
    const QUrlQuery query(url);
    for (const auto& [key, value] : query.queryItems(QUrl::FullyDecoded)) {
        Q_UNUSED(value);
        const QString normalizedKey = key.toLower();
        if (normalizedKey == QStringLiteral("api_key") ||
            normalizedKey == QStringLiteral("apikey") || normalizedKey == QStringLiteral("token") ||
            normalizedKey == QStringLiteral("access_token") ||
            (isNavidromeStream &&
             (normalizedKey == QStringLiteral("t") || normalizedKey == QStringLiteral("s")))) {
            return true;
        }
    }
    return false;
}

} // namespace memi::app
