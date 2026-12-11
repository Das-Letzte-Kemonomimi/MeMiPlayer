#include "ui/UiIcons.h"

#include <QPainter>
#include <QPixmap>
#include <QSvgRenderer>

namespace memi::ui::icons {

namespace {

QString pathsFor(Name name) {
    switch (name) {
    case Name::Settings:
        return QStringLiteral(
            "<path d='M12 8.5a3.5 3.5 0 1 0 0 7 3.5 3.5 0 0 0 0-7Z'/>"
            "<path d='m19.4 15 .1.1a1.8 1.8 0 0 1-2.5 2.5l-.1-.1a1.8 1.8 0 0 0-3 .9v.2a1.8 1.8 0 0 "
            "1-3.6 0v-.2a1.8 1.8 0 0 0-3-.9l-.1.1a1.8 1.8 0 0 1-2.5-2.5l.1-.1a1.8 1.8 0 0 "
            "0-.9-3h-.2a1.8 1.8 0 0 1 0-3.6h.2a1.8 1.8 0 0 0 .9-3l-.1-.1a1.8 1.8 0 0 1 "
            "2.5-2.5l.1.1a1.8 1.8 0 0 0 3-.9v-.2a1.8 1.8 0 0 1 3.6 0v.2a1.8 1.8 0 0 0 3 "
            ".9l.1-.1a1.8 1.8 0 0 1 2.5 2.5l-.1.1a1.8 1.8 0 0 0 .9 3h.2a1.8 1.8 0 0 1 0 "
            "3.6h-.2a1.8 1.8 0 0 0-.9 3Z'/>");
    case Name::Appearance:
        return QStringLiteral("<path d='M12 3a9 9 0 1 0 0 18h1.2a2 2 0 0 0 1.5-3.3 1.8 1.8 0 0 1 "
                              "1.4-3h.8A4.1 4.1 0 0 0 21 10.6C21 6.4 17 3 12 3Z'/>"
                              "<circle cx='7.5' cy='11' r='.8' fill='%1' stroke='none'/>"
                              "<circle cx='10' cy='7.5' r='.8' fill='%1' stroke='none'/>"
                              "<circle cx='14' cy='7.5' r='.8' fill='%1' stroke='none'/>"
                              "<circle cx='17' cy='10' r='.8' fill='%1' stroke='none'/>");
    case Name::Playback:
    case Name::Play:
        return QStringLiteral("<path d='M8 5.2v13.6L19 12 8 5.2Z' fill='%1' stroke='none'/>");
    case Name::Services:
        return QStringLiteral("<path d='M4.5 8.4a11.5 11.5 0 0 1 15 0M7.8 11.8a6.4 6.4 0 0 1 8.4 "
                              "0M10.8 15a2 2 0 0 1 2.4 0'/>"
                              "<circle cx='12' cy='18.2' r='.9' fill='%1' stroke='none'/>");
    case Name::Keyboard:
        return QStringLiteral("<rect x='3' y='6' width='18' height='12' rx='2'/>"
                              "<path d='M6.5 9.5h.1m3 0h.1m3 0h.1m3 0h.1M6.5 12.5h.1m3 0h.1m3 "
                              "0h.1m3 0h.1M8 15.5h8'/>");
    case Name::Updates:
        return QStringLiteral("<path d='M12 3v11m-4-4 4 4 4-4M5 16v3h14v-3'/>");
    case Name::About:
        return QStringLiteral("<circle cx='12' cy='12' r='9'/>"
                              "<path d='M12 11v5m0-8h.01'/>");
    case Name::FolderOpen:
        return QStringLiteral("<path d='M3 7.5A1.5 1.5 0 0 1 4.5 6h5l2 2h8A1.5 1.5 0 0 1 21 "
                              "9.5v7a1.5 1.5 0 0 1-1.5 1.5h-15A1.5 1.5 0 0 1 3 16.5v-9Z'/>"
                              "<path d='M3.5 12h17'/>");
    case Name::Equalizer:
        return QStringLiteral("<path d='M5 4v16m7-16v16m7-16v16M3 9h4m3 6h4m3-4h4'/>"
                              "<circle cx='5' cy='9' r='1.5' fill='%1' stroke='none'/>"
                              "<circle cx='12' cy='15' r='1.5' fill='%1' stroke='none'/>"
                              "<circle cx='19' cy='11' r='1.5' fill='%1' stroke='none'/>");
    case Name::Effects:
        return QStringLiteral(
            "<path d='m12 3 1.7 5.3L19 10l-5.3 1.7L12 17l-1.7-5.3L5 10l5.3-1.7L12 3Z'/>"
            "<path d='m19 15 .8 2.2L22 18l-2.2.8L19 21l-.8-2.2L16 18l2.2-.8L19 15ZM5 16l.6 1.4L7 "
            "18l-1.4.6L5 20l-.6-1.4L3 18l1.4-.6L5 16Z'/>");
    case Name::Convert:
        return QStringLiteral("<path d='M4 8h15m-4-4 4 4-4 4M20 16H5m4-4-4 4 4 4'/>");
    case Name::Fullscreen:
        return QStringLiteral("<path d='M8 4H4v4m12-4h4v4M4 16v4h4m12-4v4h-4'/>");
    case Name::MiniPlayer:
        return QStringLiteral("<rect x='3' y='4' width='14' height='12' rx='2'/>"
                              "<path d='M9 19h10a2 2 0 0 0 2-2V9m-8 8 3-3 3 3'/>");
    case Name::Queue:
        return QStringLiteral("<path d='M9 6h12M9 12h12M9 18h12'/>"
                              "<circle cx='4.5' cy='6' r='.8' fill='%1' stroke='none'/>"
                              "<circle cx='4.5' cy='12' r='.8' fill='%1' stroke='none'/>"
                              "<circle cx='4.5' cy='18' r='.8' fill='%1' stroke='none'/>");
    case Name::Previous:
        return QStringLiteral("<path d='M6 5v14m13-13-9 6 9 6V6Z'/>");
    case Name::Next:
        return QStringLiteral("<path d='M18 5v14M5 6l9 6-9 6V6Z'/>");
    case Name::Pause:
        return QStringLiteral("<path d='M8 5h3v14H8zM15 5h3v14h-3z' fill='%1' stroke='none'/>");
    case Name::Stop:
        return QStringLiteral(
            "<rect x='6' y='6' width='12' height='12' rx='1.5' fill='%1' stroke='none'/>");
    case Name::Shuffle:
        return QStringLiteral("<path d='M16 3h5v5m0-5-7 7M4 7h2.5a5 5 0 0 1 4 2l3 6a5 5 0 0 0 4 "
                              "2H21m-5-5 5 5-5 5'/>");
    case Name::Repeat:
        return QStringLiteral("<path d='M17 2l4 4-4 4M3 11V8a2 2 0 0 1 2-2h16M7 22l-4-4 "
                              "4-4m14-1v3a2 2 0 0 1-2 2H3'/>");
    case Name::RepeatOne:
        return QStringLiteral(
            "<path d='M17 2l4 4-4 4M3 11V8a2 2 0 0 1 2-2h16M7 22l-4-4 4-4m14-1v3a2 2 0 0 1-2 2H3'/>"
            "<path d='M12 10v5m-1.5-3.5L12 10l1 1'/>");
    case Name::Volume:
        return QStringLiteral(
            "<path d='M4 10v4h3l5 4V6l-5 4H4Zm11-1a4 4 0 0 1 0 6m2-9a7 7 0 0 1 0 12'/>");
    case Name::Muted:
        return QStringLiteral("<path d='M4 10v4h3l5 4V6l-5 4H4Zm11 1 5 5m0-5-5 5'/>");
    case Name::Clip:
        return QStringLiteral("<circle cx='6' cy='6' r='2.5'/>"
                              "<circle cx='6' cy='18' r='2.5'/>"
                              "<path d='m8 7 12 12M8 17l7-7m3-3 2-2'/>");
    case Name::Pin:
        return QStringLiteral("<path d='M8 4h8l-1 5 3 3v2H6v-2l3-3-1-5Zm4 10v7'/>");
    case Name::Bookmark:
        return QStringLiteral(
            "<path d='M7 3.5h10a1.5 1.5 0 0 1 1.5 1.5v16L12 17.5 5.5 21V5A1.5 1.5 0 0 1 7 3.5Z'/>");
    case Name::PictureInPicture:
        return QStringLiteral(
            "<rect x='3' y='5' width='18' height='14' rx='2'/>"
            "<rect x='12' y='11' width='6' height='5' rx='1' fill='%1' stroke='none'/>");
    case Name::Subtitles:
        return QStringLiteral("<rect x='3' y='5' width='18' height='14' rx='2'/>"
                              "<path d='M6 10h5m2 0h5M6 14h3m2 0h7'/>");
    case Name::Screenshot:
        return QStringLiteral("<path d='M4 8h3l1.5-2h7L17 8h3a1 1 0 0 1 1 1v9a1 1 0 0 1-1 1H4a1 1 "
                              "0 0 1-1-1V9a1 1 0 0 1 1-1Z'/>"
                              "<circle cx='12' cy='13' r='3.2'/>");
    case Name::Close:
        return QStringLiteral("<path d='m6 6 12 12M18 6 6 18'/>");
    case Name::Refresh:
        return QStringLiteral("<path d='M20 7v5h-5M4 17v-5h5'/>"
                              "<path d='M5.6 9A7 7 0 0 1 18 6l2 2M4 16l2 2a7 7 0 0 0 12.4-3'/>");
    case Name::Download:
        return QStringLiteral("<path d='M12 3v11m-4-4 4 4 4-4M5 16v3h14v-3'/>");
    case Name::Check:
        return QStringLiteral("<path d='m5 12 4.5 4.5L19 7'/>");
    case Name::Warning:
        return QStringLiteral("<path d='M12 3 2.8 19h18.4L12 3Z'/>"
                              "<path d='M12 9v4m0 3h.01'/>");
    case Name::Release:
        return QStringLiteral(
            "<path d='m12 3 2.5 5.2 5.7.8-4.1 4 1 5.7-5.1-2.7-5.1 2.7 1-5.7-4.1-4 5.7-.8L12 3Z'/>");
    }
    return {};
}

QPixmap render(Name name, const QColor& color) {
    QString svg =
        QStringLiteral("<svg xmlns='http://www.w3.org/2000/svg' width='48' height='48' "
                       "viewBox='0 0 24 24'><g fill='none' stroke='%1' stroke-width='1.8' "
                       "stroke-linecap='round' stroke-linejoin='round'>%2</g></svg>")
            .arg(color.name(QColor::HexRgb), pathsFor(name));
    svg.replace(QStringLiteral("%1"), color.name(QColor::HexRgb));

    QSvgRenderer renderer(svg.toUtf8());
    QPixmap pixmap(48, 48);
    pixmap.fill(Qt::transparent);
    pixmap.setDevicePixelRatio(2.0);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    renderer.render(&painter, QRectF(0, 0, 24, 24));
    return pixmap;
}

QColor colorFor(Name name) {
    switch (name) {
    case Name::Appearance:
    case Name::Clip:
    case Name::Repeat:
    case Name::RepeatOne:
    case Name::PictureInPicture:
    case Name::Screenshot:
        return QColor(244, 114, 182);
    case Name::Bookmark:
    case Name::Pin:
        return QColor(252, 211, 77);
    case Name::Services:
    case Name::Volume:
    case Name::Muted:
    case Name::Convert:
    case Name::Effects:
    case Name::Subtitles:
        return QColor(103, 232, 249);
    case Name::Stop:
    case Name::Close:
    case Name::Warning:
        return QColor(251, 113, 133);
    case Name::Updates:
    case Name::Check:
        return QColor(110, 231, 183);
    case Name::Playback:
    case Name::Play:
    case Name::Pause:
        return QColor(255, 255, 255);
    case Name::Settings:
    case Name::Keyboard:
    case Name::Fullscreen:
    case Name::MiniPlayer:
    case Name::Queue:
    case Name::Previous:
    case Name::Next:
    case Name::Shuffle:
    case Name::Equalizer:
    case Name::About:
    case Name::FolderOpen:
    case Name::Refresh:
    case Name::Download:
    case Name::Release:
        return QColor(196, 181, 253);
    }
    return QColor(196, 181, 253);
}

} // namespace

QIcon make(Name name) {
    return make(name, colorFor(name));
}

QIcon make(Name name, const QColor& color, const QColor& checkedColor) {
    QIcon result;
    result.addPixmap(render(name, color), QIcon::Normal, QIcon::Off);
    result.addPixmap(render(name, checkedColor), QIcon::Normal, QIcon::On);
    return result;
}

} // namespace memi::ui::icons
