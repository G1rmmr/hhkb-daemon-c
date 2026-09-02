#include "Platform.h"

/* TODO: NSStatusItem with an NSMenu carrying the same three commands the Win32
   tray exposes, driving TrayCallbacks. */
bool trayCreate(const TrayCallbacks *callbacks, bool enabled) {
    (void)callbacks;
    (void)enabled;
    return false;
}

void traySetEnabled(bool enabled) { (void)enabled; }

void trayDestroy(void) {
}
