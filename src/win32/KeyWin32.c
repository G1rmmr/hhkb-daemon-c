#include "KeyWin32.h"

typedef struct {
    Key Key;
    UINT VirtualKey;
} KeyMapping;

/* Physical keys come first so the reverse lookup never resolves a virtual key
   back to one of the platform-resolved semantic names at the end. */
static const KeyMapping KEY_MAPPINGS[] = {
    { KEY_ESCAPE, VK_ESCAPE },
    { KEY_TAB, VK_TAB },
    { KEY_CAPS_LOCK, VK_CAPITAL },
    { KEY_SPACE, VK_SPACE },
    { KEY_ENTER, VK_RETURN },
    { KEY_BACKSPACE, VK_BACK },
    { KEY_DELETE, VK_DELETE },
    { KEY_INSERT, VK_INSERT },
    { KEY_HOME, VK_HOME },
    { KEY_END, VK_END },
    { KEY_PAGE_UP, VK_PRIOR },
    { KEY_PAGE_DOWN, VK_NEXT },
    { KEY_LEFT, VK_LEFT },
    { KEY_RIGHT, VK_RIGHT },
    { KEY_UP, VK_UP },
    { KEY_DOWN, VK_DOWN },
    { KEY_GRAVE, VK_OEM_3 },
    { KEY_MINUS, VK_OEM_MINUS },
    { KEY_EQUAL, VK_OEM_PLUS },
    { KEY_SEMICOLON, VK_OEM_1 },
    { KEY_APOSTROPHE, VK_OEM_7 },
    { KEY_COMMA, VK_OEM_COMMA },
    { KEY_PERIOD, VK_OEM_PERIOD },
    { KEY_SLASH, VK_OEM_2 },
    { KEY_BACKSLASH, VK_OEM_5 },
    { KEY_LEFT_BRACKET, VK_OEM_4 },
    { KEY_RIGHT_BRACKET, VK_OEM_6 },
    { KEY_LEFT_CTRL, VK_LCONTROL },
    { KEY_RIGHT_CTRL, VK_RCONTROL },
    { KEY_LEFT_ALT, VK_LMENU },
    { KEY_RIGHT_ALT, VK_RMENU },
    { KEY_LEFT_SHIFT, VK_LSHIFT },
    { KEY_RIGHT_SHIFT, VK_RSHIFT },
    { KEY_LEFT_META, VK_LWIN },
    { KEY_RIGHT_META, VK_RWIN },
    { KEY_HANGUL, VK_HANGUL },
    { KEY_HANJA, VK_HANJA },

    { KEY_IME_TOGGLE, VK_HANGUL },
    { KEY_META, VK_LWIN },
    { KEY_APP_SWITCH_MOD, VK_MENU },
};

static bool keyIsInRange(Key key, Key first, Key last) { return key >= first && key <= last; }

Key keyFromVirtualKey(DWORD virtualKey) {
    size_t index;

    if(virtualKey >= 'A' && virtualKey <= 'Z') return (Key)(KEY_A + (virtualKey - 'A'));
    if(virtualKey >= '0' && virtualKey <= '9') return (Key)(KEY_0 + (virtualKey - '0'));
    if(virtualKey >= VK_F1 && virtualKey <= VK_F12) return (Key)(KEY_F1 + (virtualKey - VK_F1));

    for(index = 0; index < sizeof KEY_MAPPINGS / sizeof KEY_MAPPINGS[0]; ++index) {
        if(KEY_MAPPINGS[index].VirtualKey == virtualKey) return KEY_MAPPINGS[index].Key;
    }

    return KEY_NONE;
}

UINT virtualKeyFromKey(Key key) {
    size_t index;

    if(keyIsInRange(key, KEY_A, KEY_Z)) return (UINT)('A' + (key - KEY_A));
    if(keyIsInRange(key, KEY_0, KEY_9)) return (UINT)('0' + (key - KEY_0));
    if(keyIsInRange(key, KEY_F1, KEY_F12)) return (UINT)(VK_F1 + (key - KEY_F1));

    for(index = 0; index < sizeof KEY_MAPPINGS / sizeof KEY_MAPPINGS[0]; ++index) {
        if(KEY_MAPPINGS[index].Key == key) return KEY_MAPPINGS[index].VirtualKey;
    }

    return 0;
}

bool virtualKeyIsExtended(UINT virtualKey) {
    switch(virtualKey) {
    case VK_LWIN:
    case VK_RWIN:
    case VK_RCONTROL:
    case VK_RMENU:
    case VK_INSERT:
    case VK_DELETE:
    case VK_HOME:
    case VK_END:
    case VK_PRIOR:
    case VK_NEXT:
    case VK_LEFT:
    case VK_RIGHT:
    case VK_UP:
    case VK_DOWN:
    case VK_NUMLOCK:
    case VK_DIVIDE:
    case VK_SNAPSHOT:
        return true;
    default:
        return false;
    }
}
