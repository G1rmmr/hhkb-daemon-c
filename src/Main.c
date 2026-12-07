#include <stdio.h>

#include "App.h"
#include "Config.h"
#include "Platform.h"
#include "Remap.h"

static Remap HookedRemap;
static char ConfigFilePath[PATH_MAX_LENGTH];
static bool HasConfigFilePath;

static void emit(Decision decision) { hookEmit(&decision); }

static void loadRulesFromConfig(bool emitPendingReleases) {
    RuleSet rules;

    if(!HasConfigFilePath) return;

    if(!configLoad(ConfigFilePath, &rules)) configWriteDefaults(ConfigFilePath);

    if(emitPendingReleases)
        emit(remapSetRules(&HookedRemap, &rules));
    else remapSetRules(&HookedRemap, &rules);
}

static void handleToggle(bool enabled) {
    hookResetLayout();
    emit(remapSetEnabled(&HookedRemap, enabled));
    traySetEnabled(enabled);
}

static void handleReload(void) {
    hookResetLayout();
    loadRulesFromConfig(true);
    traySetEnabled(remapIsEnabled(&HookedRemap));
}

static void handleExit(void) { runLoopStop(); }

static bool resolveConfigPath(const char *override) {
    if(override == NULL) return configPath(ConfigFilePath, sizeof ConfigFilePath);

    return snprintf(ConfigFilePath, sizeof ConfigFilePath, "%s", override) < (int)sizeof ConfigFilePath;
}

int runDaemon(const char *configPathOverride) {
    TrayCallbacks callbacks = { handleToggle, handleReload, handleExit };

    if(!instanceAcquire()) return 0;

    remapInit(&HookedRemap);
    HasConfigFilePath = resolveConfigPath(configPathOverride);
    loadRulesFromConfig(false);

    if(!hookInstall(&HookedRemap)) {
        reportError("Failed to install the keyboard hook.");
        instanceRelease();
        return 1;
    }

    if(HookedRemap.Rules.ShowTray &&
       !trayCreate(&callbacks, remapIsEnabled(&HookedRemap))) {
        reportError("Failed to create the tray icon.");
        hookUninstall();
        instanceRelease();
        return 1;
    }

    runLoopRun();

    hookResetLayout();
    emit(remapReleaseAll(&HookedRemap));
    trayDestroy();
    hookUninstall();
    instanceRelease();
    return 0;
}
