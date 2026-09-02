#include <windows.h>

#include "Platform.h"

static HANDLE InstanceMutex;

bool instanceAcquire(void) {
    InstanceMutex = CreateMutexW(NULL, TRUE, L"Local\\hhkb-daemon-c");

    if(InstanceMutex == NULL) return false;

    if(GetLastError() == ERROR_ALREADY_EXISTS) {
        CloseHandle(InstanceMutex);
        InstanceMutex = NULL;
        return false;
    }

    return true;
}

void instanceRelease(void) {
    if(InstanceMutex != NULL) {
        ReleaseMutex(InstanceMutex);
        CloseHandle(InstanceMutex);
        InstanceMutex = NULL;
    }
}
