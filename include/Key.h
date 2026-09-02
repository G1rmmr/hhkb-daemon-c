#ifndef KEY_H_INCLUDED
#define KEY_H_INCLUDED

#include <stdbool.h>

typedef enum {
    KEY_NONE = 0,

    KEY_A, KEY_B, KEY_C, KEY_D, KEY_E,
    KEY_F, KEY_G, KEY_H, KEY_I, KEY_J,
    KEY_K, KEY_L, KEY_M, KEY_N, KEY_O,
    KEY_P, KEY_Q, KEY_R, KEY_S, KEY_T,
    KEY_U, KEY_V, KEY_W, KEY_X, KEY_Y,
    KEY_Z,

    KEY_0, KEY_1, KEY_2, KEY_3, KEY_4,
    KEY_5, KEY_6, KEY_7, KEY_8, KEY_9,

    KEY_F1, KEY_F2, KEY_F3, KEY_F4,
    KEY_F5, KEY_F6, KEY_F7, KEY_F8,
    KEY_F9, KEY_F10, KEY_F11, KEY_F12,

    KEY_ESCAPE,
    KEY_TAB,
    KEY_CAPS_LOCK,
    KEY_SPACE,
    KEY_ENTER,
    KEY_BACKSPACE,
    KEY_DELETE,
    KEY_INSERT,
    KEY_HOME,
    KEY_END,
    KEY_PAGE_UP,
    KEY_PAGE_DOWN,
    KEY_LEFT,
    KEY_RIGHT,
    KEY_UP,
    KEY_DOWN,
    KEY_GRAVE,
    KEY_MINUS,
    KEY_EQUAL,
    KEY_SEMICOLON,
    KEY_APOSTROPHE,
    KEY_COMMA,
    KEY_PERIOD,
    KEY_SLASH,
    KEY_BACKSLASH,
    KEY_LEFT_BRACKET,
    KEY_RIGHT_BRACKET,

    KEY_LEFT_CTRL,
    KEY_RIGHT_CTRL,
    KEY_LEFT_ALT,
    KEY_RIGHT_ALT,
    KEY_LEFT_SHIFT,
    KEY_RIGHT_SHIFT,
    KEY_LEFT_META,
    KEY_RIGHT_META,

    KEY_HANGUL,
    KEY_HANJA,

    /* Resolved to different physical keys by each platform backend. */
    KEY_IME_TOGGLE,
    KEY_META,
    KEY_APP_SWITCH_MOD,

    KEY_COUNT
} Key;

typedef enum {
    MODIFIER_NONE = 0,
    MODIFIER_CTRL,
    MODIFIER_ALT,
    MODIFIER_SHIFT,
    MODIFIER_META,
    MODIFIER_COUNT
} Modifier;

Key keyFromName(const char *name);

Modifier modifierFromName(const char *name);
Modifier modifierOfKey(Key key);

#endif
