#import <Foundation/Foundation.h>
#include <ApplicationServices/ApplicationServices.h>
#include <Carbon/Carbon.h>

#include "KeyMacOS.h"
#include "Platform.h"

/* Tags every event we post so the tap can skip our own synthetic keys and not
   feed them back into the remapper. Unlike the Windows backend there is no
   reliable flag for every foreign injection, so only our own are skipped. */
#define INJECT_SIGNATURE ((int64_t)0x48484B42)

static CFMachPortRef Tap;
static CFRunLoopSourceRef TapSource;
static CGEventSourceRef EmitSource;
static Remap *HookedRemap;

/* Cycles to the next selectable keyboard input source. For a setup with two
   sources, such as ABC and a Korean layout, this is the English-Korean toggle. */
static void toggleInputSource(void) {
    TISInputSourceRef current = TISCopyCurrentKeyboardInputSource();
    CFArrayRef sources = TISCreateInputSourceList(NULL, false);

    if(current != NULL && sources != NULL) {
        CFIndex count = CFArrayGetCount(sources);
        CFStringRef currentId = TISGetInputSourceProperty(current, kTISPropertyInputSourceID);

        for(CFIndex index = 0; index < count; ++index) {
            TISInputSourceRef source = (TISInputSourceRef)CFArrayGetValueAtIndex(sources, index);
            CFStringRef sourceId = TISGetInputSourceProperty(source, kTISPropertyInputSourceID);

            if(currentId != NULL && sourceId != NULL &&
               CFStringCompare(sourceId, currentId, 0) == kCFCompareEqualTo) {
                TISInputSourceRef next =
                    (TISInputSourceRef)CFArrayGetValueAtIndex(sources, (index + 1) % count);
                TISSelectInputSource(next);
                break;
            }
        }
    }

    if(sources != NULL) CFRelease(sources);
    if(current != NULL) CFRelease(current);
}

static void postKey(Key key, bool isDown) {
    unsigned short virtualKey = virtualKeyFromKey(key);
    CGEventRef event;

    if(virtualKey == 0) return;

    event = CGEventCreateKeyboardEvent(EmitSource, (CGKeyCode)virtualKey, isDown);
    if(event == NULL) return;

    CGEventSetIntegerValueField(event, kCGEventSourceUserData, INJECT_SIGNATURE);
    CGEventPost(kCGHIDEventTap, event);
    CFRelease(event);
}

void hookEmit(const Decision *decision) {
    for(size_t index = 0; index < decision->SynthCount; ++index) {
        const Synth *synth = &decision->Synths[index];

        /* ime_toggle is a semantic action, not a key: switch the input source
           once and let go of the slot rather than posting a keystroke. */
        if(synth->Key == KEY_IME_TOGGLE) {
            if(synth->Kind != SYNTH_UP) toggleInputSource();
            continue;
        }

        if(synth->Kind != SYNTH_UP) postKey(synth->Key, true);
        if(synth->Kind != SYNTH_DOWN) postKey(synth->Key, false);
    }
}

static CGEventRef feed(CGKeyCode code, bool isDown, CGEventRef event) {
    KeyEvent keyEvent;
    Decision decision;

    keyEvent.Key = keyFromVirtualKey((unsigned short)code);
    keyEvent.IsDown = isDown;
    keyEvent.IsInjected = false;

    decision = remapFeed(HookedRemap, keyEvent);
    hookEmit(&decision);

    return decision.Verdict == VERDICT_SWALLOW ? NULL : event;
}

/* A modifier press and release both arrive as kCGEventFlagsChanged, so the mask
   bit for its group tells us which way this edge went. Left and right share a
   bit, which is enough for the single-modifier rules this daemon carries. */
static bool modifierIsDown(CGEventFlags flags, CGKeyCode code) {
    switch(code) {
    case kVK_Control:
    case kVK_RightControl:
        return (flags & kCGEventFlagMaskControl) != 0;
    case kVK_Shift:
    case kVK_RightShift:
        return (flags & kCGEventFlagMaskShift) != 0;
    case kVK_Option:
    case kVK_RightOption:
        return (flags & kCGEventFlagMaskAlternate) != 0;
    case kVK_Command:
    case kVK_RightCommand:
        return (flags & kCGEventFlagMaskCommand) != 0;
    default:
        return false;
    }
}

static CGEventRef hookCallback(CGEventTapProxy proxy, CGEventType type,
                               CGEventRef event, void *userInfo) {
    CGKeyCode code;

    (void)proxy;
    (void)userInfo;

    /* The system disables a tap that is too slow or that the user interrupts,
       and says so through these types. Re-enabling is the only way back. */
    if(type == kCGEventTapDisabledByTimeout || type == kCGEventTapDisabledByUserInput) {
        CGEventTapEnable(Tap, true);
        return event;
    }

    if(CGEventGetIntegerValueField(event, kCGEventSourceUserData) == INJECT_SIGNATURE)
        return event;

    code = (CGKeyCode)CGEventGetIntegerValueField(event, kCGKeyboardEventKeycode);

    if(type == kCGEventFlagsChanged) {
        /* Caps Lock sends one flags-changed per physical press, not a down and
           an up, so feed a full tap at once. Swallowing it also stops the OS
           from toggling the Caps Lock state we are repurposing. */
        if(code == kVK_CapsLock) {
            feed(code, true, event);
            feed(code, false, event);
            return NULL;
        }

        return feed(code, modifierIsDown(CGEventGetFlags(event), code), event);
    }

    if(type == kCGEventKeyDown) return feed(code, true, event);
    if(type == kCGEventKeyUp) return feed(code, false, event);

    return event;
}

bool hookInstall(Remap *remap) {
    CGEventMask mask = CGEventMaskBit(kCGEventKeyDown) | CGEventMaskBit(kCGEventKeyUp) |
                       CGEventMaskBit(kCGEventFlagsChanged);

    /* Prompts for Accessibility permission on first run. Without it the tap
       cannot be created and the daemon has nothing to do. */
    AXIsProcessTrustedWithOptions(
        (CFDictionaryRef) @{ (__bridge id)kAXTrustedCheckOptionPrompt: @YES });

    HookedRemap = remap;
    EmitSource = CGEventSourceCreate(kCGEventSourceStateHIDSystemState);

    Tap = CGEventTapCreate(kCGSessionEventTap, kCGHeadInsertEventTap,
                           kCGEventTapOptionDefault, mask, hookCallback, NULL);
    if(Tap == NULL) {
        if(EmitSource != NULL) {
            CFRelease(EmitSource);
            EmitSource = NULL;
        }
        return false;
    }

    TapSource = CFMachPortCreateRunLoopSource(kCFAllocatorDefault, Tap, 0);
    CFRunLoopAddSource(CFRunLoopGetCurrent(), TapSource, kCFRunLoopCommonModes);
    CGEventTapEnable(Tap, true);
    return true;
}

void hookUninstall(void) {
    if(Tap != NULL) CGEventTapEnable(Tap, false);

    if(TapSource != NULL) {
        CFRunLoopRemoveSource(CFRunLoopGetCurrent(), TapSource, kCFRunLoopCommonModes);
        CFRelease(TapSource);
        TapSource = NULL;
    }

    if(Tap != NULL) {
        CFRelease(Tap);
        Tap = NULL;
    }

    if(EmitSource != NULL) {
        CFRelease(EmitSource);
        EmitSource = NULL;
    }
}
