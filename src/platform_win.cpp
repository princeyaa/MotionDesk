#include "platform.h"

#include <QScreen>
#include <QVariant>
#include <QWindow>
#include <qt_windows.h>

namespace {
DWORD processOf(HWND window)
{
    DWORD pid = 0;
    if (window)
        GetWindowThreadProcessId(window, &pid);
    return pid;
}

struct Desktop {
    HWND host = nullptr;
    HWND after = HWND_TOP;
    DWORD shell = 0;
};

BOOL CALLBACK findWorker(HWND window, LPARAM data)
{
    auto &desktop = *reinterpret_cast<Desktop *>(data);
    if (processOf(window) != desktop.shell
        || !FindWindowExW(window, nullptr, L"SHELLDLL_DefView", nullptr))
        return TRUE;

    // The classic shell paints the wallpaper in a sibling *below* the
    // icon host. Never place an ordinary top-level overlay over the icons.
    HWND worker = window;
    while ((worker = FindWindowExW(nullptr, worker, L"WorkerW", nullptr))) {
        if (processOf(worker) == desktop.shell && IsWindowVisible(worker)
            && !FindWindowExW(worker, nullptr, L"SHELLDLL_DefView", nullptr)) {
            desktop.host = worker;
            return FALSE;
        }
    }
    return TRUE;
}

Desktop desktopHost()
{
    const HWND progman = FindWindowW(L"Progman", nullptr);
    Desktop desktop;
    desktop.shell = processOf(GetShellWindow());
    if (!desktop.shell || processOf(progman) != desktop.shell)
        return {};

    // Explorer's undocumented request to separate desktop icons from the
    // backing surface. Bound the wait if the shell is busy or restarting.
    DWORD_PTR result = 0;
    SendMessageTimeoutW(progman, 0x052C, 0xD, 1, SMTO_ABORTIFHUNG, 750, &result);
    if (GetWindowLongPtrW(progman, GWL_EXSTYLE) & WS_EX_NOREDIRECTIONBITMAP) {
        // Windows 11's raised desktop. Both shell surfaces live inside
        // Progman. A layered child immediately below DefView stays visible.
        HWND icons = FindWindowExW(progman, nullptr, L"SHELLDLL_DefView", nullptr);
        if (icons && FindWindowExW(progman, nullptr, L"WorkerW", nullptr)) {
            desktop.host = progman;
            desktop.after = icons;
        }
    } else {
        EnumWindows(findWorker, reinterpret_cast<LPARAM>(&desktop));
    }
    return desktop;
}

bool fail(QString *error, const QString &message)
{
    if (error)
        *error = message;
    return false;
}
} // namespace

bool platform::attach(QWindow *window, QScreen *screen, QString *error)
{
    const Desktop desktop = desktopHost();
    if (!desktop.host)
        return fail(error, QStringLiteral("Explorer's desktop surface is unavailable. Retry after Explorer starts."));

    // Windows keeps screen origins in native pixels even when Qt scales the
    // logical width/height. Use the monitor's exact extent to avoid DPI seams.
    const QPoint origin = screen->geometry().topLeft();
    const HMONITOR monitor = MonitorFromPoint({origin.x(), origin.y()}, MONITOR_DEFAULTTONULL);
    MONITORINFO info{};
    info.cbSize = sizeof(info);
    if (!monitor || !GetMonitorInfoW(monitor, &info))
        return fail(error, QStringLiteral("The selected monitor is no longer available."));

    const RECT rect = info.rcMonitor;
    POINT pos{rect.left, rect.top};
    if (!ScreenToClient(desktop.host, &pos))
        return fail(error, QStringLiteral("Cannot locate the monitor on the desktop."));

    const HWND id = reinterpret_cast<HWND>(window->winId());
    if (!id)
        return fail(error, QStringLiteral("Cannot create a native wallpaper window."));
    const LONG_PTR style = GetWindowLongPtrW(id, GWL_STYLE);
    const LONG_PTR extended = GetWindowLongPtrW(id, GWL_EXSTYLE);
    SetWindowLongPtrW(id, GWL_STYLE, (style & ~WS_POPUP) | WS_CHILD);
    SetWindowLongPtrW(id, GWL_EXSTYLE, (extended & ~WS_EX_APPWINDOW)
                      | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_LAYERED | WS_EX_TRANSPARENT);
    if (!(GetWindowLongPtrW(id, GWL_STYLE) & WS_CHILD)
        || !SetLayeredWindowAttributes(id, 0, 255, LWA_ALPHA))
        return fail(error, QStringLiteral("Cannot prepare a click-through wallpaper."));

    // A successful SetParent can return NULL for a previously unowned HWND.
    SetParent(id, desktop.host);
    if (GetAncestor(id, GA_PARENT) != desktop.host)
        return fail(error, QStringLiteral("Explorer refused the wallpaper window."));

    if (!SetWindowPos(id, desktop.after, pos.x, pos.y, rect.right - rect.left,
                      rect.bottom - rect.top, SWP_NOACTIVATE | SWP_FRAMECHANGED))
        return fail(error, QStringLiteral("Cannot place the wallpaper on this monitor."));

    window->setProperty("desktopHost", QVariant::fromValue(reinterpret_cast<quintptr>(desktop.host)));
    window->show();
    // ShowWindow can change child stacking order. Restore the icon boundary.
    if (!isAttached(window)
        || !SetWindowPos(id, desktop.after, 0, 0, 0, 0, SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE)) {
        window->hide();
        return fail(error, QStringLiteral("Explorer changed while applying the wallpaper. Try again."));
    }
    return true;
}

bool platform::isAttached(QWindow *window)
{
    if (!window || !window->handle())
        return false;
    const HWND host = reinterpret_cast<HWND>(window->property("desktopHost").value<quintptr>());
    const HWND id = reinterpret_cast<HWND>(window->winId());
    return IsWindow(host) && processOf(id) == GetCurrentProcessId()
        && GetAncestor(id, GA_PARENT) == host && processOf(host) == processOf(GetShellWindow());
}

bool platform::onBattery()
{
    SYSTEM_POWER_STATUS status{};
    return GetSystemPowerStatus(&status) && status.ACLineStatus == 0;
}

bool platform::fullscreenActive()
{
    const HWND front = GetForegroundWindow();
    if (!front || !IsWindowVisible(front) || IsIconic(front) || front == GetShellWindow()
        || processOf(front) == GetCurrentProcessId())
        return false;
    wchar_t name[128]{};
    GetClassNameW(front, name, 128);
    if (!lstrcmpW(name, L"Progman") || !lstrcmpW(name, L"WorkerW"))
        return false;

    RECT area{};
    MONITORINFO info{};
    info.cbSize = sizeof(info);
    if (!GetClientRect(front, &area)
        || !GetMonitorInfoW(MonitorFromWindow(front, MONITOR_DEFAULTTONULL), &info))
        return false;
    MapWindowPoints(front, nullptr, reinterpret_cast<POINT *>(&area), 2);
    const RECT monitor = info.rcMonitor;
    return area.left <= monitor.left && area.top <= monitor.top
        && area.right >= monitor.right && area.bottom >= monitor.bottom;
}
