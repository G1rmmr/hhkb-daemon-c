#ifndef LAYOUT_MACOS_H_INCLUDED
#define LAYOUT_MACOS_H_INCLUDED

#include <ApplicationServices/ApplicationServices.h>
#include <stdbool.h>

typedef enum {
    MAC_PROFILE_NATIVE,
    MAC_PROFILE_GENERIC,
    MAC_PROFILE_FINDER
} MacProfile;

typedef struct {
    bool OwnsControl;
    bool IgnoreControl;
    bool SwitcherCommand;
    bool F2Down;
    bool RenameDown;
} MacLayout;

typedef enum {
    MAC_COMMAND_UNCHANGED,
    MAC_COMMAND_DOWN,
    MAC_COMMAND_UP
} MacCommandEdge;

typedef struct {
    CGKeyCode Code;
    CGEventFlags Flags;
    MacCommandEdge Command;
    bool Swallow;
} MacLayoutDecision;

MacLayoutDecision macLayoutFeed(MacLayout *layout, MacProfile profile, CGEventType type,
                                CGKeyCode code, CGEventFlags flags, bool leftControlDown);
bool macLayoutReset(MacLayout *layout);

#endif
