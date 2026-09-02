#include <stdio.h>

#include "Platform.h"

FILE *platformFileOpen(const char *path, const char *mode) { return fopen(path, mode); }

bool ensureParentDirectory(const char *path) {
    (void)path;
    return true;
}
