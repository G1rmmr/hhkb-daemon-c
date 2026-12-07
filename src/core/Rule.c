#include <string.h>

#include "Rule.h"

bool ruleKindFromName(const char *name, RuleKind *out) {
    if(name == NULL) return false;

    if(strcmp(name, "tap") == 0)
        *out = RULE_TAP;
    else if(strcmp(name, "hold") == 0)
        *out = RULE_HOLD;
    else if(strcmp(name, "latch") == 0)
        *out = RULE_LATCH;
    else return false;

    return true;
}

bool ruleIsValid(const Rule *rule) {
    if(rule->From == KEY_NONE) return false;

    switch(rule->Kind) {
    case RULE_TAP:
    case RULE_HOLD:
        return rule->To != KEY_NONE;
    case RULE_LATCH:
        return rule->TriggerMod != MODIFIER_NONE && rule->Hold != KEY_NONE;
    }

    return false;
}

bool ruleSetAppend(RuleSet *set, const Rule *rule) {
    if(set->RuleCount >= MAX_RULES || !ruleIsValid(rule)) return false;

    set->Rules[set->RuleCount++] = *rule;
    return true;
}

void ruleSetDefaults(RuleSet *set) {
    static const Rule defaults[] = {
        { RULE_TAP, KEY_CAPS_LOCK, KEY_IME_TOGGLE,
          MODIFIER_NONE, KEY_NONE, KEY_NONE },
        { RULE_HOLD, KEY_LEFT_ALT, KEY_META,
          MODIFIER_NONE, KEY_NONE, KEY_NONE },
        { RULE_LATCH, KEY_TAB, KEY_NONE,
          MODIFIER_CTRL, KEY_APP_SWITCH_MOD, KEY_ENTER },
    };

    memset(set, 0, sizeof *set);
    set->Enabled = true;
    set->ShowTray = true;
    memcpy(set->Rules, defaults, sizeof defaults);
    set->RuleCount = sizeof defaults / sizeof defaults[0];
}
