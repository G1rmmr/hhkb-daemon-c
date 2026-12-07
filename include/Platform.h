#ifndef PLATFORM_H_INCLUDED
#define PLATFORM_H_INCLUDED

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#include "Remap.h"

#define PATH_MAX_LENGTH 512

typedef struct {
    void (*OnToggle)(bool enabled);
    void (*OnReload)(void);
    void (*OnExit)(void);
} TrayCallbacks;

bool hookInstall(Remap *remap);
void hookUninstall(void);
void hookEmit(const Decision *decision);
#ifdef __APPLE__
void hookResetLayout(void);
#else
static inline void hookResetLayout(void) {}
#endif

bool trayCreate(const TrayCallbacks *callbacks, bool enabled);
void trayDestroy(void);
void traySetEnabled(bool enabled);

void runLoopRun(void);
void runLoopStop(void);

bool instanceAcquire(void);
void instanceRelease(void);

bool configPath(char *buffer, size_t size);
bool ensureParentDirectory(const char *path);

FILE *platformFileOpen(const char *path, const char *mode);
void reportError(const char *message);

#endif
