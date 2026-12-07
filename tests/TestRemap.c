#include <stdio.h>

#include "Config.h"
#include "Remap.h"

#define CHECK(condition) check((condition), #condition, __LINE__)

static int FailureCount;

static void check(bool condition, const char *text, int line) {
    if(!condition) {
        printf("FAIL line %d: %s\n", line, text);
        ++FailureCount;
    }
}

static Decision press(Remap *remap, Key key) {
    KeyEvent event = { key, true, false };

    return remapFeed(remap, event);
}

static Decision release(Remap *remap, Key key) {
    KeyEvent event = { key, false, false };

    return remapFeed(remap, event);
}

static bool synthAt(const Decision *decision, size_t index,
                    Key key, SynthKind kind) {
    return decision->SynthCount > index &&
           decision->Synths[index].Key == key &&
           decision->Synths[index].Kind == kind;
}

static void testTapRuleFiresOncePerPhysicalPress(void) {
    Remap remap;
    Decision decision;

    remapInit(&remap);

    decision = press(&remap, KEY_CAPS_LOCK);
    CHECK(decision.Verdict == VERDICT_SWALLOW);
    CHECK(decision.SynthCount == 1);
    CHECK(synthAt(&decision, 0, KEY_IME_TOGGLE, SYNTH_TAP));

    decision = press(&remap, KEY_CAPS_LOCK);
    CHECK(decision.Verdict == VERDICT_SWALLOW);
    CHECK(decision.SynthCount == 0);

    decision = release(&remap, KEY_CAPS_LOCK);
    CHECK(decision.Verdict == VERDICT_SWALLOW);
    CHECK(decision.SynthCount == 0);

    decision = press(&remap, KEY_CAPS_LOCK);
    CHECK(decision.SynthCount == 1);
}

static void testHoldRuleMirrorsOnlyTheLeftSide(void) {
    Remap remap;
    Decision decision;

    remapInit(&remap);

    decision = press(&remap, KEY_LEFT_ALT);
    CHECK(decision.Verdict == VERDICT_SWALLOW);
    CHECK(synthAt(&decision, 0, KEY_META, SYNTH_DOWN));

    decision = press(&remap, KEY_LEFT_ALT);
    CHECK(decision.SynthCount == 0);

    decision = release(&remap, KEY_LEFT_ALT);
    CHECK(decision.Verdict == VERDICT_SWALLOW);
    CHECK(synthAt(&decision, 0, KEY_META, SYNTH_UP));

    decision = press(&remap, KEY_RIGHT_ALT);
    CHECK(decision.Verdict == VERDICT_PASS);
    CHECK(decision.SynthCount == 0);
}

static void testLatchRuleHoldsUntilTheTriggerIsReleased(void) {
    Remap remap;
    Decision decision;

    remapInit(&remap);

    decision = press(&remap, KEY_LEFT_CTRL);
    CHECK(decision.Verdict == VERDICT_PASS);
    CHECK(decision.SynthCount == 0);

    decision = press(&remap, KEY_TAB);
    CHECK(decision.Verdict == VERDICT_SWALLOW);
    CHECK(decision.SynthCount == 2);
    CHECK(synthAt(&decision, 0, KEY_APP_SWITCH_MOD, SYNTH_DOWN));
    CHECK(synthAt(&decision, 1, KEY_TAB, SYNTH_TAP));

    decision = release(&remap, KEY_TAB);
    CHECK(decision.Verdict == VERDICT_SWALLOW);
    CHECK(decision.SynthCount == 0);

    decision = press(&remap, KEY_TAB);
    CHECK(decision.SynthCount == 1);
    CHECK(synthAt(&decision, 0, KEY_TAB, SYNTH_TAP));

    decision = release(&remap, KEY_LEFT_CTRL);
    CHECK(decision.Verdict == VERDICT_PASS);
    CHECK(decision.SynthCount == 2);
    CHECK(synthAt(&decision, 0, KEY_ENTER, SYNTH_TAP));
    CHECK(synthAt(&decision, 1, KEY_APP_SWITCH_MOD, SYNTH_UP));
}

static void testLatchRuleIgnoresAutoRepeat(void) {
    Remap remap;
    Decision decision;

    remapInit(&remap);
    press(&remap, KEY_LEFT_CTRL);
    press(&remap, KEY_TAB);

    /* The press arrives again with no release in between. */
    decision = press(&remap, KEY_TAB);
    CHECK(decision.Verdict == VERDICT_SWALLOW);
    CHECK(decision.SynthCount == 0);

    release(&remap, KEY_TAB);
    decision = press(&remap, KEY_TAB);
    CHECK(decision.SynthCount == 1);
    CHECK(synthAt(&decision, 0, KEY_TAB, SYNTH_TAP));

    /* Letting go of the trigger first must not leave the guard shut on a
       source key whose release never reaches the rule. */
    release(&remap, KEY_LEFT_CTRL);
    press(&remap, KEY_LEFT_CTRL);
    decision = press(&remap, KEY_TAB);
    CHECK(decision.SynthCount == 2);
    CHECK(synthAt(&decision, 0, KEY_APP_SWITCH_MOD, SYNTH_DOWN));
    CHECK(synthAt(&decision, 1, KEY_TAB, SYNTH_TAP));
}

static void testTabWithoutTheTriggerPassesThrough(void) {
    Remap remap;
    Decision decision;

    remapInit(&remap);

    decision = press(&remap, KEY_TAB);
    CHECK(decision.Verdict == VERDICT_PASS);
    CHECK(decision.SynthCount == 0);
}

static void testInjectedEventsAreNeverRemapped(void) {
    Remap remap;
    KeyEvent event = { KEY_CAPS_LOCK, true, true };
    Decision decision;

    remapInit(&remap);

    decision = remapFeed(&remap, event);
    CHECK(decision.Verdict == VERDICT_PASS);
    CHECK(decision.SynthCount == 0);
}

static void testInjectedAltIsNotTurnedIntoMeta(void) {
    Remap remap;
    KeyEvent down = { KEY_LEFT_ALT, true, true };
    KeyEvent up = { KEY_LEFT_ALT, false, true };
    Decision decision;

    remapInit(&remap);

    decision = remapFeed(&remap, down);
    CHECK(decision.Verdict == VERDICT_PASS);
    CHECK(decision.SynthCount == 0);

    decision = remapFeed(&remap, up);
    CHECK(decision.Verdict == VERDICT_PASS);
    CHECK(decision.SynthCount == 0);
}

static void testReleaseAllLeavesNoKeyStuckDown(void) {
    Remap remap;
    Decision decision;

    remapInit(&remap);
    press(&remap, KEY_LEFT_ALT);

    decision = remapReleaseAll(&remap);
    CHECK(decision.SynthCount == 1);
    CHECK(synthAt(&decision, 0, KEY_META, SYNTH_UP));

    remapInit(&remap);
    press(&remap, KEY_LEFT_CTRL);
    press(&remap, KEY_TAB);

    decision = remapReleaseAll(&remap);
    CHECK(decision.SynthCount == 1);
    CHECK(synthAt(&decision, 0, KEY_APP_SWITCH_MOD, SYNTH_UP));
}

static void testDisablingReleasesHeldKeysAndStopsRemapping(void) {
    Remap remap;
    Decision decision;

    remapInit(&remap);
    press(&remap, KEY_LEFT_ALT);

    decision = remapSetEnabled(&remap, false);
    CHECK(synthAt(&decision, 0, KEY_META, SYNTH_UP));
    CHECK(!remapIsEnabled(&remap));

    decision = press(&remap, KEY_CAPS_LOCK);
    CHECK(decision.Verdict == VERDICT_PASS);
    CHECK(decision.SynthCount == 0);

    decision = remapSetEnabled(&remap, true);
    CHECK(remapIsEnabled(&remap));

    decision = press(&remap, KEY_CAPS_LOCK);
    CHECK(decision.Verdict == VERDICT_SWALLOW);
}

static void writeText(const char *path, const char *text) {
    FILE *file = fopen(path, "w");

    if(file != NULL) {
        fputs(text, file);
        fclose(file);
    }
}

static void testConfigKeepsValidRulesAndDropsBrokenOnes(void) {
    const char *path = "hhkbd_test_config.ini";
    RuleSet rules;

    writeText(path,
              "[general]\n"
              "enabled = false\n"
              "[rule]\n"
              "kind = tap\n"
              "from = caps_lock\n"
              "to = ime_toggle\n"
              "[rule]\n"
              "kind = tap\n"
              "from = not_a_key\n"
              "to = ime_toggle\n"
              "[rule]\n"
              "kind = wobble\n"
              "from = f1\n"
              "to = f2\n"
              "[rule]  ; a trailing comment\n"
              "kind        = latch\n"
              "from        = tab\n"
              "trigger_mod = ctrl\n"
              "hold        = app_switch_mod\n"
              "commit      = enter\n");

    CHECK(configLoad(path, &rules));
    CHECK(!rules.Enabled);
    CHECK(rules.RuleCount == 2);
    CHECK(rules.Rules[0].Kind == RULE_TAP);
    CHECK(rules.Rules[0].From == KEY_CAPS_LOCK);
    CHECK(rules.Rules[0].To == KEY_IME_TOGGLE);
    CHECK(rules.Rules[1].Kind == RULE_LATCH);
    CHECK(rules.Rules[1].TriggerMod == MODIFIER_CTRL);
    CHECK(rules.Rules[1].Hold == KEY_APP_SWITCH_MOD);
    CHECK(rules.Rules[1].Commit == KEY_ENTER);

    remove(path);
}

static void testMissingConfigFallsBackToDefaults(void) {
    RuleSet rules;
    Remap remap;

    CHECK(!configLoad("hhkbd_config_that_does_not_exist.ini", &rules));
    CHECK(rules.Enabled);
#ifdef __APPLE__
    CHECK(rules.UseMacLayout);
    CHECK(rules.RuleCount == 0);
#else
    CHECK(!rules.UseMacLayout);
    CHECK(rules.RuleCount == 3);
#endif

    remapInit(&remap);
    remapSetRules(&remap, &rules);
    CHECK(press(&remap, KEY_CAPS_LOCK).Verdict ==
          (rules.UseMacLayout ? VERDICT_PASS : VERDICT_SWALLOW));
}

static void checkMatchesBuiltInDefaults(const RuleSet *actual) {
    RuleSet builtin;

    ruleSetDefaults(&builtin);
    CHECK(actual->Enabled == builtin.Enabled);
    CHECK(actual->ShowTray == builtin.ShowTray);
    CHECK(!actual->UseMacLayout);
    CHECK(actual->RuleCount == builtin.RuleCount);

    if(actual->RuleCount != builtin.RuleCount) return;

    for(size_t index = 0; index < builtin.RuleCount; ++index) {
        CHECK(actual->Rules[index].Kind == builtin.Rules[index].Kind);
        CHECK(actual->Rules[index].From == builtin.Rules[index].From);
        CHECK(actual->Rules[index].To == builtin.Rules[index].To);
        CHECK(actual->Rules[index].TriggerMod == builtin.Rules[index].TriggerMod);
        CHECK(actual->Rules[index].Hold == builtin.Rules[index].Hold);
        CHECK(actual->Rules[index].Commit == builtin.Rules[index].Commit);
    }
}

static void testWrittenDefaultConfigParsesBackToTheDefaults(void) {
    const char *path = "hhkbd_written_default.ini";
    RuleSet written;

    CHECK(configWriteDefaults(path));
    CHECK(configLoad(path, &written));
#ifdef __APPLE__
    CHECK(written.UseMacLayout);
    CHECK(written.Enabled);
    CHECK(written.ShowTray);
    CHECK(written.RuleCount == 0);
#else
    checkMatchesBuiltInDefaults(&written);
#endif

    remove(path);
}

/* The repository template still supplies the original rules on either OS. */
static void testExampleConfigMatchesBuiltInDefaults(void) {
    RuleSet example;

    CHECK(configLoad(EXAMPLE_CONFIG_PATH, &example));
    checkMatchesBuiltInDefaults(&example);
}

int main(void) {
    testTapRuleFiresOncePerPhysicalPress();
    testHoldRuleMirrorsOnlyTheLeftSide();
    testLatchRuleHoldsUntilTheTriggerIsReleased();
    testLatchRuleIgnoresAutoRepeat();
    testTabWithoutTheTriggerPassesThrough();
    testInjectedEventsAreNeverRemapped();
    testInjectedAltIsNotTurnedIntoMeta();
    testReleaseAllLeavesNoKeyStuckDown();
    testDisablingReleasesHeldKeysAndStopsRemapping();
    testConfigKeepsValidRulesAndDropsBrokenOnes();
    testMissingConfigFallsBackToDefaults();
    testWrittenDefaultConfigParsesBackToTheDefaults();
    testExampleConfigMatchesBuiltInDefaults();

    if(FailureCount > 0) {
        printf("%d check(s) failed\n", FailureCount);
        return 1;
    }

    printf("all checks passed\n");
    return 0;
}
