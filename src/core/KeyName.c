#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "Key.h"

typedef struct {
    const char *Name;
    Key Key;
} NamedKey;

static const NamedKey NAMED_KEYS[] = {
    { "escape", KEY_ESCAPE },
    { "tab", KEY_TAB },
    { "caps_lock", KEY_CAPS_LOCK },
    { "space", KEY_SPACE },
    { "enter", KEY_ENTER },
    { "backspace", KEY_BACKSPACE },
    { "delete", KEY_DELETE },
    { "insert", KEY_INSERT },
    { "home", KEY_HOME },
    { "end", KEY_END },
    { "page_up", KEY_PAGE_UP },
    { "page_down", KEY_PAGE_DOWN },
    { "left", KEY_LEFT },
    { "right", KEY_RIGHT },
    { "up", KEY_UP },
    { "down", KEY_DOWN },
    { "grave", KEY_GRAVE },
    { "minus", KEY_MINUS },
    { "equal", KEY_EQUAL },
    { "semicolon", KEY_SEMICOLON },
    { "apostrophe", KEY_APOSTROPHE },
    { "comma", KEY_COMMA },
    { "period", KEY_PERIOD },
    { "slash", KEY_SLASH },
    { "backslash", KEY_BACKSLASH },
    { "left_bracket", KEY_LEFT_BRACKET },
    { "right_bracket", KEY_RIGHT_BRACKET },
    { "left_ctrl", KEY_LEFT_CTRL },
    { "right_ctrl", KEY_RIGHT_CTRL },
    { "left_alt", KEY_LEFT_ALT },
    { "right_alt", KEY_RIGHT_ALT },
    { "left_shift", KEY_LEFT_SHIFT },
    { "right_shift", KEY_RIGHT_SHIFT },
    { "left_meta", KEY_LEFT_META },
    { "right_meta", KEY_RIGHT_META },
    { "hangul", KEY_HANGUL },
    { "hanja", KEY_HANJA },
    { "ime_toggle", KEY_IME_TOGGLE },
    { "meta", KEY_META },
    { "app_switch_mod", KEY_APP_SWITCH_MOD },
};

typedef struct {
    const char *Name;
    Modifier Modifier;
} NamedModifier;

static const NamedModifier NAMED_MODIFIERS[] = {
    { "ctrl", MODIFIER_CTRL },
    { "control", MODIFIER_CTRL },
    { "alt", MODIFIER_ALT },
    { "option", MODIFIER_ALT },
    { "shift", MODIFIER_SHIFT },
    { "meta", MODIFIER_META },
    { "win", MODIFIER_META },
    { "cmd", MODIFIER_META },
    { "command", MODIFIER_META },
    { "super", MODIFIER_META },
};

static bool normalizeName(const char *name, char *buffer, size_t size) {
    size_t index;

    if(name == NULL) return false;

    for(index = 0; name[index] != '\0'; ++index) {
        if(index + 1 >= size) return false;
        buffer[index] = (char)tolower((unsigned char)name[index]);
    }

    buffer[index] = '\0';
    return index > 0;
}

static Key keyFromAlphanumericName(const char *name) {
    size_t length = strlen(name);

    if(length == 1) {
        if(name[0] >= 'a' && name[0] <= 'z') return (Key)(KEY_A + (name[0] - 'a'));
        if(name[0] >= '0' && name[0] <= '9') return (Key)(KEY_0 + (name[0] - '0'));
        return KEY_NONE;
    }

    if(name[0] == 'f' && length <= 3) {
        int number = atoi(name + 1);
        if(number >= 1 && number <= 12) return (Key)(KEY_F1 + number - 1);
    }

    return KEY_NONE;
}

Key keyFromName(const char *name) {
    char normalized[32];
    size_t index;

    if(!normalizeName(name, normalized, sizeof normalized)) return KEY_NONE;

    for(index = 0; index < sizeof NAMED_KEYS / sizeof NAMED_KEYS[0]; ++index) {
        if(strcmp(normalized, NAMED_KEYS[index].Name) == 0) return NAMED_KEYS[index].Key;
    }

    return keyFromAlphanumericName(normalized);
}

Modifier modifierFromName(const char *name) {
    char normalized[32];
    size_t index;

    if(!normalizeName(name, normalized, sizeof normalized)) return MODIFIER_NONE;

    for(index = 0; index < sizeof NAMED_MODIFIERS / sizeof NAMED_MODIFIERS[0]; ++index) {
        if(strcmp(normalized, NAMED_MODIFIERS[index].Name) == 0) return NAMED_MODIFIERS[index].Modifier;
    }

    return MODIFIER_NONE;
}

Modifier modifierOfKey(Key key) {
    switch(key) {
    case KEY_LEFT_CTRL:
    case KEY_RIGHT_CTRL:
        return MODIFIER_CTRL;
    case KEY_LEFT_ALT:
    case KEY_RIGHT_ALT:
    case KEY_APP_SWITCH_MOD:
        return MODIFIER_ALT;
    case KEY_LEFT_SHIFT:
    case KEY_RIGHT_SHIFT:
        return MODIFIER_SHIFT;
    case KEY_LEFT_META:
    case KEY_RIGHT_META:
    case KEY_META:
        return MODIFIER_META;
    default:
        return MODIFIER_NONE;
    }
}
