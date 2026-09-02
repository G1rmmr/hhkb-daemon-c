#include <windows.h>
#include <stdio.h>
#include <wchar.h>

#include "Platform.h"

static bool widen(const char *utf8, wchar_t *out, int count) {
    return MultiByteToWideChar(CP_UTF8, 0, utf8, -1, out, count) > 0;
}

bool configPath(char *buffer, size_t size) {
    wchar_t roaming[MAX_PATH];
    wchar_t path[PATH_MAX_LENGTH];

    if(GetEnvironmentVariableW(L"APPDATA", roaming, MAX_PATH) == 0) return false;

    swprintf(path, PATH_MAX_LENGTH, L"%s\\hhkb-daemon\\config.ini", roaming);
    return WideCharToMultiByte(CP_UTF8, 0, path, -1, buffer, (int)size, NULL, NULL) > 0;
}

bool ensureParentDirectory(const char *path) {
    wchar_t wide[PATH_MAX_LENGTH];
    wchar_t *separator;

    if(!widen(path, wide, PATH_MAX_LENGTH)) return false;

    separator = wcsrchr(wide, L'\\');
    if(separator == NULL) return true;

    *separator = L'\0';
    return CreateDirectoryW(wide, NULL) != FALSE || GetLastError() == ERROR_ALREADY_EXISTS;
}

FILE *platformFileOpen(const char *path, const char *mode) {
    wchar_t widePath[PATH_MAX_LENGTH];
    wchar_t wideMode[8];

    if(!widen(path, widePath, PATH_MAX_LENGTH) || !widen(mode, wideMode, 8)) return NULL;

    return _wfopen(widePath, wideMode);
}

void reportError(const char *message) {
    wchar_t wide[512];

    if(widen(message, wide, 512)) MessageBoxW(NULL, wide, L"hhkb-daemon", MB_OK | MB_ICONERROR);
}
