#pragma once

#include <QString>

class QScreen;
class QWindow;

// Call on the Qt GUI thread. The owner retains its QWindow and destroys it to
// restore the original desktop. Rebuild windows after monitor layout changes.
namespace platform {
bool attach(QWindow *window, QScreen *screen, QString *error);
bool isAttached(QWindow *window);
bool onBattery();
bool fullscreenActive();
}
