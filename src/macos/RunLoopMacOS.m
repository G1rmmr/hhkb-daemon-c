#include <CoreFoundation/CoreFoundation.h>

#include "Platform.h"

static CFRunLoopRef ActiveRunLoop;

void runLoopRun(void) {
    ActiveRunLoop = CFRunLoopGetCurrent();
    CFRunLoopRun();
}

void runLoopStop(void) { if(ActiveRunLoop != NULL) CFRunLoopStop(ActiveRunLoop); }
