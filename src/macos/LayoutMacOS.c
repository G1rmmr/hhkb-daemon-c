#include <Carbon/Carbon.h>
#include <IOKit/hidsystem/IOLLEvent.h>

#include "LayoutMacOS.h"

static const CGEventFlags CHORD_MODIFIERS = kCGEventFlagMaskControl | kCGEventFlagMaskShift |
                                           kCGEventFlagMaskAlternate | kCGEventFlagMaskCommand;

static CGEventFlags withoutLeftControl(CGEventFlags flags) {
    flags &= ~(CGEventFlags)NX_DEVICELCTLKEYMASK;
    if((flags & NX_DEVICERCTLKEYMASK) == 0) flags &= ~kCGEventFlagMaskControl;
    return flags;
}

bool macLayoutReset(MacLayout *layout) {
    bool releaseCommand = layout->SwitcherCommand;

    layout->SwitcherCommand = false;
    layout->IgnoreControl = layout->OwnsControl;
    return releaseCommand;
}

MacLayoutDecision macLayoutFeed(MacLayout *layout, MacProfile profile, CGEventType type,
                                CGKeyCode code, CGEventFlags flags, bool leftControlDown) {
    MacLayoutDecision decision = { .Code = code, .Flags = flags };
    bool keyboard = type == kCGEventKeyDown || type == kCGEventKeyUp;

    if(profile == MAC_PROFILE_NATIVE && layout->OwnsControl && macLayoutReset(layout))
        decision.Command = MAC_COMMAND_UP;

    if(type == kCGEventFlagsChanged && code == kVK_Control) {
        if(!leftControlDown && layout->OwnsControl) {
            if(macLayoutReset(layout)) decision.Command = MAC_COMMAND_UP;
            layout->OwnsControl = false;
            layout->IgnoreControl = false;
            decision.Swallow = true;
        } else if(leftControlDown && profile != MAC_PROFILE_NATIVE) {
            layout->OwnsControl = true;
            decision.Swallow = true;
        }
        return decision;
    }

    /* Keep the down, repeat and up paired even if Finder loses focus. */
    if(keyboard && code == kVK_F2) {
        if(type == kCGEventKeyDown && !layout->F2Down) {
            layout->F2Down = true;
            layout->RenameDown = profile == MAC_PROFILE_FINDER &&
                                 (flags & CHORD_MODIFIERS) == 0 && !layout->OwnsControl;
        }
        if(layout->RenameDown) decision.Code = kVK_Return;
        if(type == kCGEventKeyUp) {
            layout->F2Down = false;
            layout->RenameDown = false;
        }
    }

    if(!layout->OwnsControl) return decision;

    decision.Flags = withoutLeftControl(flags);
    if(layout->IgnoreControl) return decision;

    if(type == kCGEventFlagsChanged && !layout->SwitcherCommand) return decision;

    CGEventFlags otherModifiers = decision.Flags & (CHORD_MODIFIERS & ~kCGEventFlagMaskShift);
    if(!layout->SwitcherCommand && keyboard && otherModifiers == 0) {
        if(code == kVK_LeftArrow || code == kVK_RightArrow) {
            decision.Flags |= kCGEventFlagMaskAlternate | NX_DEVICELALTKEYMASK;
            return decision;
        }

        if(code == kVK_Tab && type == kCGEventKeyDown) {
            layout->SwitcherCommand = true;
            decision.Command = MAC_COMMAND_DOWN;
        }

        if(profile == MAC_PROFILE_FINDER && code == kVK_ANSI_N &&
           (decision.Flags & kCGEventFlagMaskShift) == 0)
            decision.Flags |= kCGEventFlagMaskShift | NX_DEVICELSHIFTKEYMASK;
    }

    decision.Flags |= kCGEventFlagMaskCommand | NX_DEVICELCMDKEYMASK;
    return decision;
}
