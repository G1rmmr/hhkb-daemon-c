#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/file.h>
#include <unistd.h>

#include "Platform.h"

static int LockDescriptor = -1;

bool instanceAcquire(void) {
    char path[PATH_MAX_LENGTH];
    char *separator;

    if(!configPath(path, sizeof path)) return false;

    separator = strrchr(path, '/');
    if(separator == NULL) return false;

    snprintf(separator + 1, sizeof path - (size_t)(separator + 1 - path), "lock");

    if(!ensureParentDirectory(path)) return false;

    LockDescriptor = open(path, O_CREAT | O_RDWR, 0600);
    if(LockDescriptor < 0) return false;

    if(flock(LockDescriptor, LOCK_EX | LOCK_NB) != 0) {
        close(LockDescriptor);
        LockDescriptor = -1;
        return false;
    }

    return true;
}

void instanceRelease(void) {
    if(LockDescriptor >= 0) {
        flock(LockDescriptor, LOCK_UN);
        close(LockDescriptor);
        LockDescriptor = -1;
    }
}
