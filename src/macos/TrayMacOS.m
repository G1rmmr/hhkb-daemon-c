#import <Cocoa/Cocoa.h>

#include "Platform.h"

@interface HhkbTrayTarget : NSObject
@end

static TrayCallbacks Callbacks;
static bool TrayEnabled;
static NSStatusItem *StatusItem;
static NSMenuItem *ToggleItem;
static HhkbTrayTarget *Target;

@implementation HhkbTrayTarget
- (void)toggle:(id)sender {
    (void)sender;
    Callbacks.OnToggle(!TrayEnabled);
}
- (void)reload:(id)sender {
    (void)sender;
    Callbacks.OnReload();
}
- (void)quit:(id)sender {
    (void)sender;
    Callbacks.OnExit();
}
@end

bool trayCreate(const TrayCallbacks *callbacks, bool enabled) {
    NSMenu *menu;
    NSMenuItem *reloadItem;
    NSMenuItem *quitItem;

    Callbacks = *callbacks;
    TrayEnabled = enabled;

    [NSApplication sharedApplication];

    Target = [[HhkbTrayTarget alloc] init];
    StatusItem = [[NSStatusBar systemStatusBar] statusItemWithLength:NSVariableStatusItemLength];
    StatusItem.button.title = @"H";
    StatusItem.button.toolTip = @"hhkb-daemon";

    menu = [[NSMenu alloc] init];

    ToggleItem = [[NSMenuItem alloc] initWithTitle:@"리매핑 사용"
                                            action:@selector(toggle:)
                                     keyEquivalent:@""];
    ToggleItem.target = Target;
    ToggleItem.state = enabled ? NSControlStateValueOn : NSControlStateValueOff;
    [menu addItem:ToggleItem];

    reloadItem = [[NSMenuItem alloc] initWithTitle:@"설정 다시 읽기"
                                            action:@selector(reload:)
                                     keyEquivalent:@""];
    reloadItem.target = Target;
    [menu addItem:reloadItem];

    [menu addItem:[NSMenuItem separatorItem]];

    quitItem = [[NSMenuItem alloc] initWithTitle:@"종료"
                                          action:@selector(quit:)
                                   keyEquivalent:@""];
    quitItem.target = Target;
    [menu addItem:quitItem];

    StatusItem.menu = menu;
    return true;
}

void traySetEnabled(bool enabled) {
    TrayEnabled = enabled;

    if(ToggleItem != nil)
        ToggleItem.state = enabled ? NSControlStateValueOn : NSControlStateValueOff;
}

void trayDestroy(void) {
    if(StatusItem != nil) {
        [[NSStatusBar systemStatusBar] removeStatusItem:StatusItem];
        StatusItem = nil;
        ToggleItem = nil;
    }
}
