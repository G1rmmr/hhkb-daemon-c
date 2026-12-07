#include <Carbon/Carbon.h>
#include <IOKit/hidsystem/IOLLEvent.h>
#include <stdio.h>

#include "KeyMacOS.h"
#include "LayoutMacOS.h"

#define CHECK(condition) check((condition), #condition, __LINE__)

static const CGEventFlags CTRL = kCGEventFlagMaskControl | NX_DEVICELCTLKEYMASK;
static const CGEventFlags RIGHT_CTRL = kCGEventFlagMaskControl | NX_DEVICERCTLKEYMASK;
static const CGEventFlags SHIFT = kCGEventFlagMaskShift | NX_DEVICERSHIFTKEYMASK;

static int Failures;

static void check(bool condition, const char *text, int line) {
    if(condition) return;
    fprintf(stderr, "FAIL line %d: %s\n", line, text);
    ++Failures;
}

static MacLayoutDecision pressControl(MacLayout *layout, MacProfile profile) {
    return macLayoutFeed(layout, profile, kCGEventFlagsChanged, kVK_Control, CTRL, true);
}

static void testShortcutsAndNativeModifiers(void) {
    MacLayout layout = {0};
    CHECK(pressControl(&layout, MAC_PROFILE_GENERIC).Swallow);

    MacLayoutDecision copy =
        macLayoutFeed(&layout, MAC_PROFILE_GENERIC, kCGEventKeyDown, kVK_ANSI_C, CTRL, false);
    CHECK(copy.Code == kVK_ANSI_C && !copy.Swallow);
    CHECK((copy.Flags & (kCGEventFlagMaskControl | kCGEventFlagMaskCommand)) ==
          kCGEventFlagMaskCommand);

    MacLayoutDecision select =
        macLayoutFeed(&layout, MAC_PROFILE_GENERIC, kCGEventKeyDown, kVK_LeftArrow,
                      CTRL | SHIFT, false);
    CHECK(select.Flags == (SHIFT | kCGEventFlagMaskAlternate | NX_DEVICELALTKEYMASK));
    CHECK(select.Command == MAC_COMMAND_UNCHANGED);

    MacLayoutDecision mouse =
        macLayoutFeed(&layout, MAC_PROFILE_GENERIC, kCGEventLeftMouseDown, 0, CTRL, false);
    CHECK((mouse.Flags & kCGEventFlagMaskCommand) != 0);

    MacLayoutDecision release =
        macLayoutFeed(&layout, MAC_PROFILE_GENERIC, kCGEventFlagsChanged, kVK_Control,
                      RIGHT_CTRL, false);
    CHECK(release.Swallow && !layout.OwnsControl);
    MacLayoutDecision rightControl =
        macLayoutFeed(&layout, MAC_PROFILE_GENERIC, kCGEventKeyDown, kVK_ANSI_C, RIGHT_CTRL, false);
    CHECK(rightControl.Flags == RIGHT_CTRL);
}

static void testAppSwitcher(void) {
    MacLayout layout = {0};
    CHECK(pressControl(&layout, MAC_PROFILE_GENERIC).Swallow);

    MacLayoutDecision tab =
        macLayoutFeed(&layout, MAC_PROFILE_GENERIC, kCGEventKeyDown, kVK_Tab, CTRL | SHIFT, false);
    CHECK(tab.Command == MAC_COMMAND_DOWN);
    CHECK(tab.Flags & kCGEventFlagMaskCommand);
    CHECK(tab.Flags & kCGEventFlagMaskShift);
    tab = macLayoutFeed(&layout, MAC_PROFILE_GENERIC, kCGEventKeyUp, kVK_Tab, CTRL, false);
    CHECK(tab.Command == MAC_COMMAND_UNCHANGED && layout.SwitcherCommand);
    tab = macLayoutFeed(&layout, MAC_PROFILE_GENERIC, kCGEventKeyDown, kVK_Tab, CTRL, false);
    CHECK(tab.Command == MAC_COMMAND_UNCHANGED);

    MacLayoutDecision release =
        macLayoutFeed(&layout, MAC_PROFILE_GENERIC, kCGEventFlagsChanged, kVK_Control, 0, false);
    CHECK(release.Command == MAC_COMMAND_UP && release.Swallow);
    CHECK(!layout.SwitcherCommand);
}

static void testAppChangeAndReset(void) {
    MacLayout layout = {0};
    pressControl(&layout, MAC_PROFILE_GENERIC);
    macLayoutFeed(&layout, MAC_PROFILE_GENERIC, kCGEventKeyDown, kVK_Tab, CTRL, false);
    CHECK(macLayoutReset(&layout));
    CHECK(!macLayoutReset(&layout));

    MacLayoutDecision afterReset =
        macLayoutFeed(&layout, MAC_PROFILE_GENERIC, kCGEventKeyDown, kVK_ANSI_C, CTRL, false);
    CHECK(afterReset.Flags == 0);

    MacLayoutDecision release =
        macLayoutFeed(&layout, MAC_PROFILE_NATIVE, kCGEventFlagsChanged, kVK_Control, 0, false);
    CHECK(release.Swallow);
    CHECK(!pressControl(&layout, MAC_PROFILE_NATIVE).Swallow);

    MacLayoutDecision native =
        macLayoutFeed(&layout, MAC_PROFILE_NATIVE, kCGEventKeyDown, kVK_Tab, CTRL, false);
    CHECK(native.Flags == CTRL && native.Command == MAC_COMMAND_UNCHANGED);
}

static void testFinderAndCapsLock(void) {
    MacLayout layout = {0};
    MacLayoutDecision rename =
        macLayoutFeed(&layout, MAC_PROFILE_FINDER, kCGEventKeyDown, kVK_F2, 0, false);
    CHECK(rename.Code == kVK_Return);
    rename = macLayoutFeed(&layout, MAC_PROFILE_NATIVE, kCGEventKeyUp, kVK_F2, 0, false);
    CHECK(rename.Code == kVK_Return);
    rename = macLayoutFeed(&layout, MAC_PROFILE_GENERIC, kCGEventKeyDown, kVK_F2, 0, false);
    CHECK(rename.Code == kVK_F2);
    rename = macLayoutFeed(&layout, MAC_PROFILE_FINDER, kCGEventKeyDown, kVK_F2, 0, false);
    CHECK(rename.Code == kVK_F2);
    macLayoutFeed(&layout, MAC_PROFILE_FINDER, kCGEventKeyUp, kVK_F2, 0, false);

    MacLayoutDecision caps =
        macLayoutFeed(&layout, MAC_PROFILE_FINDER, kCGEventFlagsChanged, kVK_CapsLock,
                      kCGEventFlagMaskAlphaShift, false);
    CHECK(!caps.Swallow && caps.Flags == kCGEventFlagMaskAlphaShift);

    pressControl(&layout, MAC_PROFILE_FINDER);
    MacLayoutDecision folder =
        macLayoutFeed(&layout, MAC_PROFILE_FINDER, kCGEventKeyDown, kVK_ANSI_N, CTRL, false);
    CHECK((folder.Flags & (kCGEventFlagMaskCommand | kCGEventFlagMaskShift)) ==
          (kCGEventFlagMaskCommand | kCGEventFlagMaskShift));
    CHECK((folder.Flags & kCGEventFlagMaskControl) == 0);
}

int main(void) {
    testShortcutsAndNativeModifiers();
    testAppSwitcher();
    testAppChangeAndReset();
    testFinderAndCapsLock();
    CHECK(virtualKeyFromKey(KEY_A) == kVK_ANSI_A);
    CHECK(virtualKeyFromKey(KEY_NONE) < 0);
    return Failures == 0 ? 0 : 1;
}
