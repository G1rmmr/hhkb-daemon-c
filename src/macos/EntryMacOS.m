#import <Foundation/Foundation.h>
#include <string.h>

#include "App.h"
#include "Platform.h"

static const char USAGE[] = "usage: hhkb-daemon [--config <path>]";

static bool isConfigOption(const char *argument) {
    return strcmp(argument, "--config") == 0 || strcmp(argument, "-c") == 0;
}

int main(int argc, char **argv) {
    const char *override = NULL;

    for(int index = 1; index < argc; ++index) {
        if(!isConfigOption(argv[index]) || index + 1 >= argc) {
            reportError(USAGE);
            return 1;
        }

        override = argv[++index];
    }

    @autoreleasepool {
        return runDaemon(override);
    }
}
