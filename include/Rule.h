#ifndef RULE_H_INCLUDED
#define RULE_H_INCLUDED

#include <stdbool.h>
#include <stddef.h>

#include "Key.h"

#define MAX_RULES 16

typedef enum {
    RULE_TAP,
    RULE_HOLD,
    RULE_LATCH
} RuleKind;

typedef struct {
    RuleKind Kind;
    Key From;
    Key To;
    Modifier TriggerMod;
    Key Hold;
    Key Commit;
} Rule;

typedef struct {
    Rule Rules[MAX_RULES];
    size_t RuleCount;
    bool Enabled;
    bool ShowTray;
    bool UseMacLayout;
} RuleSet;

bool ruleKindFromName(const char *name, RuleKind *out);
bool ruleIsValid(const Rule *rule);
bool ruleSetAppend(RuleSet *set, const Rule *rule);
void ruleSetDefaults(RuleSet *set);

#endif
