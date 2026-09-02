#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "Platform.h"

bool configPath(char *buffer, size_t size) {
    const char *home = getenv("HOME");

    if(home == NULL) return false;

    return snprintf(buffer, size, "%s/Library/Application Support/hhkb-daemon/config.ini",
                    home) < (int)size;
}

bool ensureParentDirectory(const char *path) {
    char directory[PATH_MAX_LENGTH];
    char *separator;

    if(snprintf(directory, sizeof directory, "%s", path) >= (int)sizeof directory) return false;

    separator = strrchr(directory, '/');
    if(separator == NULL) return true;

    *separator = '\0';
    return mkdir(directory, 0755) == 0 || errno == EEXIST;
}

FILE *platformFileOpen(const char *path, const char *mode) { return fopen(path, mode); }

void reportError(const char *message) { fprintf(stderr, "hhkb-daemon: %s\n", message); }
