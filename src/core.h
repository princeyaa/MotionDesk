#pragma once
#include <QFileInfo>
#include <QJsonObject>
#include <QRect>
#include <QUrl>

namespace core {
enum Layout { Individual, Mirror, Span };
enum Kind { Invalid, Photo, Video, Gif };

inline Kind kind(const QUrl &url)
{
    if (url.scheme() == "qrc")
        return QStringList{"Ember", "Tide", "Solstice", "Petal"}.contains(QFileInfo(url.path()).baseName())
                && url.path() == "/assets/" + QFileInfo(url.path()).baseName() + ".jpg" ? Photo : Invalid;
    if (!url.isLocalFile() || !url.host().isEmpty())
        return Invalid;
    const QString suffix = QFileInfo(url.toLocalFile()).suffix().toLower();
    if (QStringList{"png","jpg","jpeg","webp","bmp"}.contains(suffix))
        return Photo;
    if (suffix == "gif")
        return Gif;
    if (QStringList{"mp4","mov","m4v","webm","mkv","avi"}.contains(suffix))
        return Video;
    return Invalid;
}

inline QRect bounds(const QList<QRect> &screens)
{
    QRect canvas;
    for (const auto &rect : screens) canvas |= rect;
    return canvas;
}

// Each output is a viewport on one virtual canvas. Cropping happens once in canvas space.
inline QRectF viewport(QRect output, QRect canvas)
{
    if (canvas.isEmpty()) return {};
    const QPoint delta = output.topLeft() - canvas.topLeft();
    return {double(delta.x()) / canvas.width(), double(delta.y()) / canvas.height(),
            double(output.width()) / canvas.width(), double(output.height()) / canvas.height()};
}

inline double scale(QSize src, QSize target, bool fit)
{
    if (src.isEmpty() || target.isEmpty()) return 0;
    double x = double(target.width()) / src.width(), y = double(target.height()) / src.height();
    return fit ? qMin(x,y) : qMax(x,y);
}

inline bool shouldPause(bool manual, bool batterySaver, bool battery,
                        bool fullscreenSaver, bool fullscreen)
{
    return manual || (batterySaver && battery) || (fullscreenSaver && fullscreen);
}

inline QJsonObject plan(QJsonObject old, int mode, const QString &key, const QUrl &url, bool fit)
{
    QJsonObject entry{{"url", url.toString()}, {"fit", fit}};
    if (mode == Individual) {
        QJsonObject displays = old["displays"].toObject();
        displays.insert(key, entry);
        old["displays"] = displays;
    } else {
        old["shared"] = entry;
    }
    old["mode"] = mode;
    return old;
}

inline QJsonObject assignment(const QJsonObject &plan, const QString &key)
{
    return plan["mode"].toInt() == Individual ?
        plan["displays"].toObject()[key].toObject() : plan["shared"].toObject();
}
}
