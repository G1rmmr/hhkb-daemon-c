#import <AppKit/AppKit.h>
#include <ApplicationServices/ApplicationServices.h>
#include <Carbon/Carbon.h>
#include <IOKit/hidsystem/IOLLEvent.h>

#include "KeyMacOS.h"
#include "LayoutMacOS.h"
#include "Platform.h"

/* Tags every event we post so the tap can skip our own synthetic keys and not
   feed them back into the remapper. Unlike the Windows backend there is no
   reliable flag for every foreign injection, so only our own are skipped. */
#define INJECT_SIGNATURE ((int64_t)0x48484B42)

static CFMachPortRef Tap;
static CFRunLoopSourceRef TapSource;
static CGEventSourceRef EmitSource;
static Remap *HookedRemap;
static MacLayout Layout;
static MacProfile ForegroundProfile;
static id AppActivationObserver;
static bool SuppressEscape;

static MacProfile profileForApp(NSRunningApplication *app) {
    NSString *bundleId = app.bundleIdentifier;
    static NSArray<NSString *> *nativeApps;
    if(nativeApps == nil) {
        nativeApps = [@[
            @"com.apple.Terminal", @"com.googlecode.iterm2", @"dev.warp.Warp-Stable",
            @"com.github.wez.wezterm", @"org.alacritty",
            @"com.parsec.Parsec", @"com.microsoft.rdc.macos", @"com.microsoft.rdc.macos.beta",
            @"com.vmware.fusion", @"com.parallels.desktop.console",
            @"org.virtualbox.app.VirtualBoxVM"
        ] retain];
    }

    if([bundleId isEqualToString:@"com.apple.finder"]) return MAC_PROFILE_FINDER;
    if(bundleId != nil && [nativeApps containsObject:bundleId]) return MAC_PROFILE_NATIVE;
    return MAC_PROFILE_GENERIC;
}

static void postSwitcherCommand(CGEventTapProxy proxy, MacCommandEdge edge, CGEventFlags flags) {
    if(edge == MAC_COMMAND_UNCHANGED || (flags & NX_DEVICELCMDKEYMASK) != 0) return;

    bool down = edge == MAC_COMMAND_DOWN;
    CGEventRef event = CGEventCreateKeyboardEvent(EmitSource, kVK_Command, down);
    if(event == NULL) return;

    CGEventSetType(event, kCGEventFlagsChanged);
    if(down) flags |= kCGEventFlagMaskCommand | NX_DEVICELCMDKEYMASK;
    CGEventSetFlags(event, flags);
    CGEventSetIntegerValueField(event, kCGEventSourceUserData, INJECT_SIGNATURE);
    if(proxy != NULL) CGEventTapPostEvent(proxy, event);
    else CGEventPost(kCGSessionEventTap, event);
    CFRelease(event);
}

void hookResetLayout(void) {
    if(!macLayoutReset(&Layout)) return;

    CGEventFlags flags = CGEventSourceFlagsState(kCGEventSourceStateHIDSystemState);
    flags &= ~(CGEventFlags)NX_DEVICELCTLKEYMASK;
    if((flags & NX_DEVICERCTLKEYMASK) == 0) flags &= ~kCGEventFlagMaskControl;
    postSwitcherCommand(NULL, MAC_COMMAND_UP, flags);
}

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
    int virtualKey = virtualKeyFromKey(key);
    CGEventRef event;

    if(virtualKey < 0) return;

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

static bool isPhysicalKeyDown(CGKeyCode code) {
    return CGEventSourceKeyState(kCGEventSourceStateHIDSystemState, code);
}

static CGEventRef feedLayout(CGEventTapProxy proxy, CGEventType type, CGKeyCode code,
                             CGEventRef event, bool active) {
    if(code == kVK_Escape && type == kCGEventKeyDown &&
       (SuppressEscape || (active && isPhysicalKeyDown(kVK_Control) &&
                           isPhysicalKeyDown(kVK_Option)))) {
        if(!SuppressEscape) {
            hookResetLayout();
            Decision released = remapSetEnabled(HookedRemap, false);
            hookEmit(&released);
            traySetEnabled(false);
            SuppressEscape = true;
        }
        return NULL;
    }
    if(code == kVK_Escape && type == kCGEventKeyUp && SuppressEscape) {
        SuppressEscape = false;
        return NULL;
    }

    CGEventFlags flags = CGEventGetFlags(event);
    if((flags & kCGEventFlagMaskControl) != 0 &&
       (flags & (NX_DEVICELCTLKEYMASK | NX_DEVICERCTLKEYMASK)) == 0 &&
       isPhysicalKeyDown(kVK_RightControl))
        flags |= NX_DEVICERCTLKEYMASK;
    bool controlDown = type == kCGEventFlagsChanged && code == kVK_Control &&
                       isPhysicalKeyDown(kVK_Control);
    MacProfile profile = active ? ForegroundProfile : MAC_PROFILE_NATIVE;
    MacLayoutDecision decision = macLayoutFeed(&Layout, profile, type, code, flags, controlDown);

    if(decision.Command != MAC_COMMAND_UNCHANGED) {
        CGEventFlags physicalFlags = CGEventSourceFlagsState(kCGEventSourceStateHIDSystemState);
        CGEventFlags commandFlags = decision.Flags &
                                    ~(kCGEventFlagMaskCommand | (CGEventFlags)NX_DEVICELCMDKEYMASK);
        commandFlags |= physicalFlags & (kCGEventFlagMaskCommand | NX_DEVICELCMDKEYMASK);
        postSwitcherCommand(proxy, decision.Command, commandFlags);
    }

    if(decision.Swallow) return NULL;

    if(decision.Code != code) {
        const UniChar returnCharacter = '\r';
        CGEventSetIntegerValueField(event, kCGKeyboardEventKeycode, decision.Code);
        CGEventKeyboardSetUnicodeString(event, 1, &returnCharacter);
    }
    CGEventSetFlags(event, decision.Flags);
    return event;
}

static CGEventRef hookCallback(CGEventTapProxy proxy, CGEventType type,
                               CGEventRef event, void *userInfo) {
    (void)userInfo;

    if(type == kCGEventTapDisabledByTimeout || type == kCGEventTapDisabledByUserInput) {
        hookResetLayout();
        if(!isPhysicalKeyDown(kVK_Control)) {
            Layout.OwnsControl = false;
            Layout.IgnoreControl = false;
        }
        if(!isPhysicalKeyDown(kVK_F2)) {
            Layout.F2Down = false;
            Layout.RenameDown = false;
        }
        SuppressEscape = SuppressEscape && isPhysicalKeyDown(kVK_Escape);
        Decision released = remapReleaseAll(HookedRemap);
        hookEmit(&released);
        CGEventTapEnable(Tap, true);
        return event;
    }

    if(CGEventGetIntegerValueField(event, kCGEventSourceUserData) == INJECT_SIGNATURE)
        return event;

    bool keyboard = type == kCGEventKeyDown || type == kCGEventKeyUp ||
                    type == kCGEventFlagsChanged;
    CGKeyCode code = keyboard
        ? (CGKeyCode)CGEventGetIntegerValueField(event, kCGKeyboardEventKeycode)
        : 0;

    bool useLayout = HookedRemap->Rules.UseMacLayout;
    if(useLayout || Layout.OwnsControl || (code == kVK_F2 && Layout.F2Down) ||
       (code == kVK_Escape && SuppressEscape)) {
        if(CGEventGetIntegerValueField(event, kCGEventSourceUnixProcessID) != 0) return event;
        return feedLayout(proxy, type, code, event, useLayout && remapIsEnabled(HookedRemap));
    }

    if(type == kCGEventFlagsChanged) {
        if(code == kVK_CapsLock) {
            CGEventRef down = feed(code, true, event);
            CGEventRef up = feed(code, false, event);
            return down == NULL || up == NULL ? NULL : event;
        }

        return feed(code, isPhysicalKeyDown(code), event);
    }

    if(type == kCGEventKeyDown) return feed(code, true, event);
    if(type == kCGEventKeyUp) return feed(code, false, event);

    return event;
}

bool hookInstall(Remap *remap) {
    CGEventMask mask = CGEventMaskBit(kCGEventKeyDown) | CGEventMaskBit(kCGEventKeyUp) |
                       CGEventMaskBit(kCGEventFlagsChanged) | CGEventMaskBit(kCGEventScrollWheel) |
                       CGEventMaskBit(kCGEventLeftMouseDown) | CGEventMaskBit(kCGEventLeftMouseUp) |
                       CGEventMaskBit(kCGEventRightMouseDown) | CGEventMaskBit(kCGEventRightMouseUp) |
                       CGEventMaskBit(kCGEventOtherMouseDown) | CGEventMaskBit(kCGEventOtherMouseUp) |
                       CGEventMaskBit(kCGEventLeftMouseDragged) |
                       CGEventMaskBit(kCGEventRightMouseDragged) |
                       CGEventMaskBit(kCGEventOtherMouseDragged);

    AXIsProcessTrustedWithOptions(
        (CFDictionaryRef) @{ (__bridge id)kAXTrustedCheckOptionPrompt: @YES });
    if(@available(macOS 10.15, *)) {
        if(!CGPreflightListenEventAccess()) CGRequestListenEventAccess();
    }

    HookedRemap = remap;
    EmitSource = CGEventSourceCreate(kCGEventSourceStateHIDSystemState);
    if(EmitSource == NULL) return false;

    Tap = CGEventTapCreate(kCGSessionEventTap, kCGHeadInsertEventTap,
                           kCGEventTapOptionDefault, mask, hookCallback, NULL);
    if(Tap == NULL) {
        reportError("Allow Accessibility and Input Monitoring in System Settings, then relaunch.");
        hookUninstall();
        return false;
    }

    TapSource = CFMachPortCreateRunLoopSource(kCFAllocatorDefault, Tap, 0);
    if(TapSource == NULL) {
        hookUninstall();
        return false;
    }

    NSWorkspace *workspace = [NSWorkspace sharedWorkspace];
    ForegroundProfile = profileForApp(workspace.frontmostApplication);
    AppActivationObserver = [workspace.notificationCenter
        addObserverForName:NSWorkspaceDidActivateApplicationNotification
                    object:nil
                     queue:[NSOperationQueue mainQueue]
                usingBlock:^(NSNotification *notification) {
        ForegroundProfile = profileForApp(notification.userInfo[NSWorkspaceApplicationKey]);
        if(ForegroundProfile == MAC_PROFILE_NATIVE) hookResetLayout();
    }];

    CFRunLoopAddSource(CFRunLoopGetCurrent(), TapSource, kCFRunLoopCommonModes);
    CGEventTapEnable(Tap, true);
    return true;
}

void hookUninstall(void) {
    if(AppActivationObserver != nil) {
        [[[NSWorkspace sharedWorkspace] notificationCenter] removeObserver:AppActivationObserver];
        AppActivationObserver = nil;
    }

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
