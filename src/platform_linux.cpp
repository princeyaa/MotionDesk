#include "platform.h"

#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QScreen>
#include <QWindow>

#include <xcb/xcb.h>
#include <algorithm>
#include <cstdlib>
#include <cstring>

namespace {
xcb_connection_t *connection()
{
    // A forced xcb backend under Xwayland cannot own the Wayland desktop.
    if (QGuiApplication::platformName() != QStringLiteral("xcb")
        || qgetenv("XDG_SESSION_TYPE") == "wayland"
        || !qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY"))
        return nullptr;
    auto *app = qGuiApp->nativeInterface<QNativeInterface::QX11Application>();
    return app ? app->connection() : nullptr;
}

xcb_atom_t atom(xcb_connection_t *server, const char *name)
{
    const auto cookie = xcb_intern_atom(server, 0, std::strlen(name), name);
    auto *reply = xcb_intern_atom_reply(server, cookie, nullptr);
    const xcb_atom_t id = reply ? reply->atom : XCB_ATOM_NONE;
    std::free(reply);
    return id;
}

QList<quint32> property(xcb_connection_t *server, xcb_window_t window,
                        xcb_atom_t key, xcb_atom_t type)
{
    const auto cookie = xcb_get_property(server, 0, window, key, type, 0, 1024);
    auto *reply = xcb_get_property_reply(server, cookie, nullptr);
    QList<quint32> result;
    if (reply && reply->type == type && reply->format == 32 && reply->value_len) {
        auto *begin = static_cast<const quint32 *>(xcb_get_property_value(reply));
        result = QList<quint32>(begin, begin + reply->value_len);
    }
    std::free(reply);
    return result;
}

QByteArray readValue(const QDir &supply, const QString &name)
{
    QFile file(supply.filePath(name));
    return file.open(QIODevice::ReadOnly) ? file.readLine(128).trimmed() : QByteArray();
}
} // namespace

bool platform::attach(QWindow *window, QScreen *screen, QString *error)
{
    auto *server = connection();
    if (!server) {
        if (error)
            *error = QStringLiteral("Live wallpapers need an X11 session. Wayland and Xwayland are not supported yet.");
        return false;
    }
    window->setFlag(Qt::WindowStaysOnBottomHint);
    window->setGeometry(screen->geometry());
    const auto id = static_cast<xcb_window_t>(window->winId());
    const xcb_atom_t desktop = atom(server, "_NET_WM_WINDOW_TYPE_DESKTOP");
    const auto cookie = xcb_get_geometry(server, id);
    auto *geometry = xcb_get_geometry_reply(server, cookie, nullptr);
    const xcb_window_t root = geometry ? geometry->root : XCB_WINDOW_NONE;
    std::free(geometry);
    if (!root || !desktop || !property(server, root, atom(server, "_NET_SUPPORTED"),
                                       XCB_ATOM_ATOM).contains(desktop)) {
        if (error)
            *error = QStringLiteral("The X11 window manager does not advertise EWMH desktop windows.");
        return false;
    }

    // The WM reads these hints on the first map. Avoid override-redirect:
    // the compositor remains in charge of the desktop's stacking order.
    xcb_change_property(server, XCB_PROP_MODE_REPLACE, id, atom(server, "_NET_WM_WINDOW_TYPE"),
                        XCB_ATOM_ATOM, 32, 1, &desktop);
    const quint32 everyWorkspace = 0xffffffffu;
    xcb_change_property(server, XCB_PROP_MODE_REPLACE, id, atom(server, "_NET_WM_DESKTOP"),
                        XCB_ATOM_CARDINAL, 32, 1, &everyWorkspace);
    const xcb_atom_t states[] = {atom(server, "_NET_WM_STATE_BELOW"),
                                 atom(server, "_NET_WM_STATE_SKIP_TASKBAR"),
                                 atom(server, "_NET_WM_STATE_SKIP_PAGER")};
    xcb_change_property(server, XCB_PROP_MODE_REPLACE, id, atom(server, "_NET_WM_STATE"),
                        XCB_ATOM_ATOM, 32, 3, states);
    window->show();
    return true;
}

bool platform::isAttached(QWindow *window)
{
    return window && window->handle() && window->isVisible();
}

bool platform::onBattery()
{
    const QDir supplies(QStringLiteral("/sys/class/power_supply"));
    const auto entries = supplies.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &entry : entries) {
        const QDir supply(supplies.filePath(entry));
        if (readValue(supply, QStringLiteral("type")) == "Battery"
            && readValue(supply, QStringLiteral("scope")) != "Device"
            && readValue(supply, QStringLiteral("status")) == "Discharging")
            return true;
    }
    return false;
}

bool platform::fullscreenActive()
{
    auto *server = connection();
    if (!server)
        return false;
    // Atoms live for the X server session. Avoid interning on every poll.
    static const auto active = atom(server, "_NET_ACTIVE_WINDOW");
    static const auto state = atom(server, "_NET_WM_STATE");
    static const auto fullscreen = atom(server, "_NET_WM_STATE_FULLSCREEN");
    auto screens = xcb_setup_roots_iterator(xcb_get_setup(server));
    for (; screens.rem; xcb_screen_next(&screens)) {
        const auto front = property(server, screens.data->root, active, XCB_ATOM_WINDOW).value(0);
        if (front && property(server, front, state, XCB_ATOM_ATOM).contains(fullscreen))
            return true;
    }
    return false;
}
