#include <string.h>

#include "Remap.h"

static void decisionInit(Decision *decision) {
    decision->Verdict = VERDICT_PASS;
    decision->SynthCount = 0;
}

static void decisionPush(Decision *decision, Key key, SynthKind kind) {
    if(key == KEY_NONE || decision->SynthCount >= MAX_SYNTH) return;

    decision->Synths[decision->SynthCount].Key = key;
    decision->Synths[decision->SynthCount].Kind = kind;
    ++decision->SynthCount;
}

void remapInit(Remap *remap) {
    memset(remap, 0, sizeof *remap);
    ruleSetDefaults(&remap->Rules);
    remap->Enabled = remap->Rules.Enabled;
}

bool remapIsEnabled(const Remap *remap) { return remap->Enabled; }

static void feedTapRule(Remap *remap, size_t index, KeyEvent event,
                        Decision *decision) {
    RuleState *state = &remap->States[index];

    if(event.IsDown) {
        if(!state->SourceDown) {
            state->SourceDown = true;
            decisionPush(decision, remap->Rules.Rules[index].To, SYNTH_TAP);
        }
    } else {
        state->SourceDown = false;
    }

    decision->Verdict = VERDICT_SWALLOW;
}

static void feedHoldRule(Remap *remap, size_t index, KeyEvent event,
                         Decision *decision) {
    RuleState *state = &remap->States[index];

    if(event.IsDown) {
        if(!state->SourceDown) {
            state->SourceDown = true;
            decisionPush(decision, remap->Rules.Rules[index].To, SYNTH_DOWN);
        }
    } else if(state->SourceDown) {
        state->SourceDown = false;
        decisionPush(decision, remap->Rules.Rules[index].To, SYNTH_UP);
    }

    decision->Verdict = VERDICT_SWALLOW;
}

static void feedLatchRule(Remap *remap, size_t index, KeyEvent event,
                          Decision *decision) {
    const Rule *rule = &remap->Rules.Rules[index];
    RuleState *state = &remap->States[index];

    /* Auto-repeat resends the press with no release in between, and each step
       costs two injected events, so honouring repeats turns one held key into
       a storm the hook callback has to outrun. One step per physical press. */
    if(!event.IsDown) {
        state->SourceDown = false;
    } else if(!state->SourceDown) {
        state->SourceDown = true;

        if(!state->Latched) {
            state->Latched = true;
            decisionPush(decision, rule->Hold, SYNTH_DOWN);
        }
        decisionPush(decision, rule->From, SYNTH_TAP);
    }

    decision->Verdict = VERDICT_SWALLOW;
}

static void releaseLatchesForModifier(Remap *remap, Modifier modifier,
                                      Decision *decision) {
    for(size_t index = 0; index < remap->Rules.RuleCount; ++index) {
        const Rule *rule = &remap->Rules.Rules[index];

        if(rule->Kind != RULE_LATCH || rule->TriggerMod != modifier) continue;
        if(!remap->States[index].Latched) continue;

        remap->States[index].Latched = false;
        remap->States[index].SourceDown = false;

        /* A synthesised modifier release alone does not always make the task
           switcher keep its highlighted entry, so confirm before letting go. */
        decisionPush(decision, rule->Commit, SYNTH_TAP);
        decisionPush(decision, rule->Hold, SYNTH_UP);
    }
}

static bool feedMatchingRule(Remap *remap, KeyEvent event,
                             Decision *decision) {
    for(size_t index = 0; index < remap->Rules.RuleCount; ++index) {
        const Rule *rule = &remap->Rules.Rules[index];

        if(rule->From != event.Key) continue;

        switch(rule->Kind) {
        case RULE_TAP:
            feedTapRule(remap, index, event, decision);
            return true;
        case RULE_HOLD:
            feedHoldRule(remap, index, event, decision);
            return true;
        case RULE_LATCH:
            if(remap->ModifierDown[rule->TriggerMod] || remap->States[index].Latched) {
                feedLatchRule(remap, index, event, decision);
                return true;
            }
            break;
        }
    }

    return false;
}

Decision remapFeed(Remap *remap, KeyEvent event) {
    Decision decision;
    Modifier modifier;

    decisionInit(&decision);

    if(event.IsSelfInjected || event.Key == KEY_NONE || !remap->Enabled) return decision;

    if(feedMatchingRule(remap, event, &decision)) return decision;

    /* Only keys that reach the operating system count towards modifier state;
       a key a rule swallowed was never seen by anything downstream. */
    modifier = modifierOfKey(event.Key);
    if(modifier != MODIFIER_NONE) {
        remap->ModifierDown[modifier] = event.IsDown;
        if(!event.IsDown) releaseLatchesForModifier(remap, modifier, &decision);
    }

    return decision;
}

Decision remapReleaseAll(Remap *remap) {
    Decision decision;

    decisionInit(&decision);

    for(size_t index = 0; index < remap->Rules.RuleCount; ++index) {
        const Rule *rule = &remap->Rules.Rules[index];
        RuleState *state = &remap->States[index];

        if(rule->Kind == RULE_HOLD && state->SourceDown)
            decisionPush(&decision, rule->To, SYNTH_UP);
        else if(rule->Kind == RULE_LATCH && state->Latched)
            decisionPush(&decision, rule->Hold, SYNTH_UP);

        state->SourceDown = false;
        state->Latched = false;
    }

    memset(remap->ModifierDown, 0, sizeof remap->ModifierDown);
    return decision;
}

Decision remapSetRules(Remap *remap, const RuleSet *rules) {
    Decision decision = remapReleaseAll(remap);

    remap->Rules = *rules;
    remap->Enabled = rules->Enabled;
    memset(remap->States, 0, sizeof remap->States);
    return decision;
}

Decision remapSetEnabled(Remap *remap, bool enabled) {
    Decision decision = remapReleaseAll(remap);

    remap->Enabled = enabled;
    return decision;
}
