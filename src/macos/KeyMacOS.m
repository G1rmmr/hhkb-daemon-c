#include <Carbon/Carbon.h>

#include "KeyMacOS.h"

typedef struct {
    Key Key;
    unsigned short VirtualKey;
} KeyMapping;

/* Physical keys come first so the reverse lookup resolves a virtual key back to
   a physical name rather than to one of the platform-resolved semantic names at
   the end. macOS virtual keys follow physical position, not the alphabet, so
   every letter and digit needs an explicit entry. */
static const KeyMapping KEY_MAPPINGS[] = {
    { KEY_A, kVK_ANSI_A }, { KEY_B, kVK_ANSI_B }, { KEY_C, kVK_ANSI_C },
    { KEY_D, kVK_ANSI_D }, { KEY_E, kVK_ANSI_E }, { KEY_F, kVK_ANSI_F },
    { KEY_G, kVK_ANSI_G }, { KEY_H, kVK_ANSI_H }, { KEY_I, kVK_ANSI_I },
    { KEY_J, kVK_ANSI_J }, { KEY_K, kVK_ANSI_K }, { KEY_L, kVK_ANSI_L },
    { KEY_M, kVK_ANSI_M }, { KEY_N, kVK_ANSI_N }, { KEY_O, kVK_ANSI_O },
    { KEY_P, kVK_ANSI_P }, { KEY_Q, kVK_ANSI_Q }, { KEY_R, kVK_ANSI_R },
    { KEY_S, kVK_ANSI_S }, { KEY_T, kVK_ANSI_T }, { KEY_U, kVK_ANSI_U },
    { KEY_V, kVK_ANSI_V }, { KEY_W, kVK_ANSI_W }, { KEY_X, kVK_ANSI_X },
    { KEY_Y, kVK_ANSI_Y }, { KEY_Z, kVK_ANSI_Z },

    { KEY_0, kVK_ANSI_0 }, { KEY_1, kVK_ANSI_1 }, { KEY_2, kVK_ANSI_2 },
    { KEY_3, kVK_ANSI_3 }, { KEY_4, kVK_ANSI_4 }, { KEY_5, kVK_ANSI_5 },
    { KEY_6, kVK_ANSI_6 }, { KEY_7, kVK_ANSI_7 }, { KEY_8, kVK_ANSI_8 },
    { KEY_9, kVK_ANSI_9 },

    { KEY_F1, kVK_F1 }, { KEY_F2, kVK_F2 }, { KEY_F3, kVK_F3 },
    { KEY_F4, kVK_F4 }, { KEY_F5, kVK_F5 }, { KEY_F6, kVK_F6 },
    { KEY_F7, kVK_F7 }, { KEY_F8, kVK_F8 }, { KEY_F9, kVK_F9 },
    { KEY_F10, kVK_F10 }, { KEY_F11, kVK_F11 }, { KEY_F12, kVK_F12 },

    { KEY_ESCAPE, kVK_Escape },
    { KEY_TAB, kVK_Tab },
    { KEY_CAPS_LOCK, kVK_CapsLock },
    { KEY_SPACE, kVK_Space },
    { KEY_ENTER, kVK_Return },
    { KEY_BACKSPACE, kVK_Delete },
    { KEY_DELETE, kVK_ForwardDelete },
    { KEY_INSERT, kVK_Help },
    { KEY_HOME, kVK_Home },
    { KEY_END, kVK_End },
    { KEY_PAGE_UP, kVK_PageUp },
    { KEY_PAGE_DOWN, kVK_PageDown },
    { KEY_LEFT, kVK_LeftArrow },
    { KEY_RIGHT, kVK_RightArrow },
    { KEY_UP, kVK_UpArrow },
    { KEY_DOWN, kVK_DownArrow },
    { KEY_GRAVE, kVK_ANSI_Grave },
    { KEY_MINUS, kVK_ANSI_Minus },
    { KEY_EQUAL, kVK_ANSI_Equal },
    { KEY_SEMICOLON, kVK_ANSI_Semicolon },
    { KEY_APOSTROPHE, kVK_ANSI_Quote },
    { KEY_COMMA, kVK_ANSI_Comma },
    { KEY_PERIOD, kVK_ANSI_Period },
    { KEY_SLASH, kVK_ANSI_Slash },
    { KEY_BACKSLASH, kVK_ANSI_Backslash },
    { KEY_LEFT_BRACKET, kVK_ANSI_LeftBracket },
    { KEY_RIGHT_BRACKET, kVK_ANSI_RightBracket },

    { KEY_LEFT_CTRL, kVK_Control },
    { KEY_RIGHT_CTRL, kVK_RightControl },
    { KEY_LEFT_ALT, kVK_Option },
    { KEY_RIGHT_ALT, kVK_RightOption },
    { KEY_LEFT_SHIFT, kVK_Shift },
    { KEY_RIGHT_SHIFT, kVK_RightShift },
    { KEY_LEFT_META, kVK_Command },
    { KEY_RIGHT_META, kVK_RightCommand },

    /* No portable keycode exists for the Korean Hangul and Hanja keys. The JIS
       Kana and Eisu keys sit in the same place and are the closest match. */
    { KEY_HANGUL, kVK_JIS_Kana },
    { KEY_HANJA, kVK_JIS_Eisu },

    /* meta and app_switch_mod are both Command. ime_toggle is not a key here:
       the hook switches the input source instead, so it has no entry. */
    { KEY_META, kVK_Command },
    { KEY_APP_SWITCH_MOD, kVK_Command },
};

Key keyFromVirtualKey(unsigned short virtualKey) {
    for(size_t index = 0; index < sizeof KEY_MAPPINGS / sizeof KEY_MAPPINGS[0]; ++index) {
        if(KEY_MAPPINGS[index].VirtualKey == virtualKey) return KEY_MAPPINGS[index].Key;
    }

    return KEY_NONE;
}

unsigned short virtualKeyFromKey(Key key) {
    for(size_t index = 0; index < sizeof KEY_MAPPINGS / sizeof KEY_MAPPINGS[0]; ++index) {
        if(KEY_MAPPINGS[index].Key == key) return KEY_MAPPINGS[index].VirtualKey;
    }

    return 0;
}
