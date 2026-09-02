#ifndef REMAP_H_INCLUDED
#define REMAP_H_INCLUDED

#include "Event.h"
#include "Rule.h"

typedef struct {
    bool SourceDown;
    bool Latched;
} RuleState;

typedef struct {
    RuleSet Rules;
    RuleState States[MAX_RULES];
    bool ModifierDown[MODIFIER_COUNT];
    bool Enabled;
} Remap;

void remapInit(Remap *remap);
Decision remapFeed(Remap *remap, KeyEvent event);

/* Each of these returns the keys that must be synthesised to leave no
   modifier stuck down when rules change underneath a held key. */
Decision remapReleaseAll(Remap *remap);
Decision remapSetRules(Remap *remap, const RuleSet *rules);
Decision remapSetEnabled(Remap *remap, bool enabled);

bool remapIsEnabled(const Remap *remap);

#endif
