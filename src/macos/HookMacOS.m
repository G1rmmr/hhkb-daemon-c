#include "Platform.h"

/* TODO: CGEventTapCreate(kCGSessionEventTap, kCGHeadInsertEventTap, ...) and
   return NULL from the tap callback for VERDICT_SWALLOW. Needs the process to be
   granted Accessibility permission, which is why the target is an app bundle. */
bool hookInstall(Remap *remap) {
    (void)remap;
    return false;
}

void hookUninstall(void) {
}

/* TODO: CGEventCreateKeyboardEvent + CGEventPost, tagging each event through
   CGEventSetIntegerValueField(kCGEventSourceUserData) so the tap can skip it. */
void hookEmit(const Decision *decision) { (void)decision; }
