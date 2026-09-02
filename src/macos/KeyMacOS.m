#include "KeyMacOS.h"

/* TODO: mirror src/win32/KeyWin32.c against the kVK_* constants from
   <Carbon/HIToolbox/Events.h>. The semantic keys resolve differently here:
   KEY_IME_TOGGLE is the input-source shortcut rather than a key,
   KEY_META and KEY_APP_SWITCH_MOD are both Command. */

Key keyFromVirtualKey(unsigned short virtualKey) {
    (void)virtualKey;
    return KEY_NONE;
}

unsigned short virtualKeyFromKey(Key key) {
    (void)key;
    return 0;
}
