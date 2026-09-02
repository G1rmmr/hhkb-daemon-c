#include <windows.h>
#include <shellapi.h>
#include <wchar.h>

#include "App.h"
#include "Platform.h"

static const char USAGE[] = "usage: hhkb-daemon [--config <path>]";

static char ConfigOverride[PATH_MAX_LENGTH];

static bool isConfigOption(const wchar_t *argument) {
    return wcscmp(argument, L"--config") == 0 || wcscmp(argument, L"-c") == 0;
}

static bool parseArguments(int count, wchar_t **arguments, const char **override) {
    for(int index = 1; index < count; ++index) {
        if(!isConfigOption(arguments[index]) || index + 1 >= count) return false;

        ++index;
        if(WideCharToMultiByte(CP_UTF8, 0, arguments[index], -1,
                               ConfigOverride, PATH_MAX_LENGTH, NULL, NULL) <= 0) return false;

        *override = ConfigOverride;
    }

    return true;
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous, PWSTR commandLine, int show) {
    const char *override = NULL;
    wchar_t **arguments;
    int count = 0;
    bool parsed;

    (void)instance;
    (void)previous;
    (void)commandLine;
    (void)show;

    arguments = CommandLineToArgvW(GetCommandLineW(), &count);
    if(arguments == NULL) return 1;

    parsed = parseArguments(count, arguments, &override);
    LocalFree(arguments);

    if(!parsed) {
        reportError(USAGE);
        return 1;
    }

    return runDaemon(override);
}
