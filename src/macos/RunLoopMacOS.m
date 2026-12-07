#import <Cocoa/Cocoa.h>
#include <signal.h>

#include "Platform.h"

/* NSStatusItem and its menu need the AppKit event loop, and the event tap added
   to the main run loop is serviced by it just the same. The accessory policy
   keeps the daemon out of the Dock and the app switcher. */
void runLoopRun(void) {
    @autoreleasepool {
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyAccessory];
        /* launchctl bootout sends SIGTERM. Stop through AppKit so the
           daemon releases remapped modifiers before removing the tap. */
        dispatch_source_t stopSignal = dispatch_source_create(DISPATCH_SOURCE_TYPE_SIGNAL,
                                                               SIGTERM, 0,
                                                               dispatch_get_main_queue());
        if(stopSignal == NULL) {
            [NSApp run];
            return;
        }

        void (*previous)(int) = signal(SIGTERM, SIG_IGN);
        dispatch_source_set_event_handler(stopSignal, ^{ runLoopStop(); });
        dispatch_resume(stopSignal);
        [NSApp run];

        dispatch_source_cancel(stopSignal);
        dispatch_release(stopSignal);
        if(previous != SIG_ERR) signal(SIGTERM, previous);
    }
}

void runLoopStop(void) {
    [NSApp stop:nil];

    /* -stop is honoured only after one more event is pulled from the queue, so
       post a dummy event to wake the loop at once. */
    NSEvent *event = [NSEvent otherEventWithType:NSEventTypeApplicationDefined
                                        location:NSZeroPoint
                                   modifierFlags:0
                                       timestamp:0
                                    windowNumber:0
                                         context:nil
                                         subtype:0
                                           data1:0
                                           data2:0];
    [NSApp postEvent:event atStart:YES];
}
