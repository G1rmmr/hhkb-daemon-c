#include <windows.h>

#include "Platform.h"

void runLoopRun(void) {
    MSG message;

    while(GetMessageW(&message, NULL, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
}

void runLoopStop(void) { PostQuitMessage(0); }
