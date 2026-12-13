#include "platform.h"

#include <QScreen>
#include <QWindow>

#import <AppKit/AppKit.h>
#import <CoreGraphics/CoreGraphics.h>
#import <IOKit/ps/IOPSKeys.h>
#import <IOKit/ps/IOPowerSources.h>

namespace {
NSWindow *nativeWindow(QWindow *window)
{
    // Qt exposes its NSView through winId(). Qt retains ownership.
    NSView *view = (__bridge NSView *)(reinterpret_cast<void *>(window->winId()));
    return view.window;
}

NSWindowLevel wallpaperLevel()
{
    return CGWindowLevelForKey(kCGDesktopWindowLevelKey) + 1;
}
} // namespace

bool platform::attach(QWindow *window, QScreen *screen, QString *error)
{
    window->setGeometry(screen->geometry());
    NSWindow *native = nativeWindow(window);
    if (!native) {
        if (error)
            *error = QStringLiteral("Cannot create a macOS desktop window.");
        return false;
    }
    native.hasShadow = NO;
    native.ignoresMouseEvents = YES;
    native.hidesOnDeactivate = NO;
    native.excludedFromWindowsMenu = YES;
    native.collectionBehavior = NSWindowCollectionBehaviorCanJoinAllSpaces
                              | NSWindowCollectionBehaviorStationary
                              | NSWindowCollectionBehaviorIgnoresCycle;
    native.level = wallpaperLevel();
    window->show();
    native.level = wallpaperLevel();
    return true;
}

bool platform::isAttached(QWindow *window)
{
    return window && window->handle() && nativeWindow(window).level == wallpaperLevel();
}

bool platform::onBattery()
{
    CFTypeRef snapshot = IOPSCopyPowerSourcesInfo();
    if (!snapshot)
        return false;
    CFStringRef source = IOPSGetProvidingPowerSourceType(snapshot);
    const bool battery = source && CFEqual(source, CFSTR(kIOPSBatteryPowerValue));
    CFRelease(snapshot);
    return battery;
}

bool platform::fullscreenActive()
{
    // Check our own windows, without collecting information about other apps.
    // A second visible wallpaper should continue playing in a separate Space.
    bool found = false;
    for (NSWindow *window in NSApp.windows) {
        if (window.level != wallpaperLevel())
            continue;
        found = true;
        if (window.occlusionState & NSWindowOcclusionStateVisible)
            return false;
    }
    return found;
}
