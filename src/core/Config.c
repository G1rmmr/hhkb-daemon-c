#include <stdio.h>
#include <string.h>

#include "Config.h"
#include "Ini.h"
#include "Platform.h"

static const char DEFAULT_CONFIG_TEXT[] =
#ifdef __APPLE__
    "[general]\n"
    "enabled = true\n"
    "tray    = true\n"
    "\n"
    "; Use the HHKB layout on macOS. Set layout = rules to use [rule] entries.\n"
    "[macos]\n"
    "layout = mirkey\n";
#else
    "; hhkb-daemon configuration / hhkb-daemon 설정 파일\n"
    ";\n"
    "; kind = tap   : send \"to\" once on press, swallow the original\n"
    ";                누를 때 to 를 한 번 보내고 원본은 삼킨다\n"
    "; kind = hold  : hold \"to\" down while \"from\" is held, swallow the original\n"
    ";                누르고 있는 동안 to 를 대신 눌러 두고 원본은 삼킨다\n"
    "; kind = latch : hold \"hold\" down while \"trigger_mod\" is held, then send\n"
    ";                \"commit\" and let go once it is released\n"
    ";                trigger_mod 가 눌린 동안 hold 를 붙잡아 두고,\n"
    ";                trigger_mod 를 떼면 commit 을 보낸 뒤 hold 를 놓는다\n"
    ";\n"
    "; ime_toggle / meta / app_switch_mod are resolved by the platform.\n"
    "; ime_toggle / meta / app_switch_mod 는 플랫폼이 알아서 해석하는 이름이다.\n"
    "\n"
    "; tray = false 로 두면 트레이 아이콘을 숨긴다. 이때 종료, 토글, 다시 읽기 메뉴가 없어진다.\n"
    "; tray = false hides the tray icon. The quit, toggle and reload menu go with it.\n"
    "[general]\n"
    "enabled = true\n"
    "tray    = true\n"
    "\n"
    "[rule]\n"
    "kind = tap\n"
    "from = caps_lock\n"
    "to   = ime_toggle\n"
    "\n"
    "[rule]\n"
    "kind = hold\n"
    "from = left_alt\n"
    "to   = meta\n"
    "\n"
    "[rule]\n"
    "kind        = latch\n"
    "from        = tab\n"
    "trigger_mod = ctrl\n"
    "hold        = app_switch_mod\n"
    "commit      = enter\n";
#endif

typedef struct {
    RuleSet *Set;
    Rule Current;
    size_t CurrentSectionIndex;
    bool HasCurrent;
    bool KindSeen;
} ConfigParseState;

static bool parseBool(const char *value) {
    return strcmp(value, "true") == 0 || strcmp(value, "1") == 0 ||
           strcmp(value, "yes") == 0 || strcmp(value, "on") == 0;
}

static void flushCurrentRule(ConfigParseState *state) {
    if(state->HasCurrent && state->KindSeen) ruleSetAppend(state->Set, &state->Current);

    state->HasCurrent = false;
    state->KindSeen = false;
}

static void beginRule(ConfigParseState *state, size_t sectionIndex) {
    flushCurrentRule(state);
    memset(&state->Current, 0, sizeof state->Current);
    state->CurrentSectionIndex = sectionIndex;
    state->HasCurrent = true;
}

static void handleEntry(void *user, size_t sectionIndex, const char *section,
                        const char *key, const char *value) {
    ConfigParseState *state = user;

    if(strcmp(section, "general") == 0) {
        if(strcmp(key, "enabled") == 0) state->Set->Enabled = parseBool(value);
        else if(strcmp(key, "tray") == 0) state->Set->ShowTray = parseBool(value);
        return;
    }

    if(strcmp(section, "macos") == 0) {
        if(strcmp(key, "layout") == 0) state->Set->UseMacLayout = strcmp(value, "mirkey") == 0;
        return;
    }

    if(strcmp(section, "rule") != 0) return;

    if(!state->HasCurrent || state->CurrentSectionIndex != sectionIndex) beginRule(state, sectionIndex);

    if(strcmp(key, "kind") == 0)
        state->KindSeen = ruleKindFromName(value, &state->Current.Kind);
    else if(strcmp(key, "from") == 0)
        state->Current.From = keyFromName(value);
    else if(strcmp(key, "to") == 0)
        state->Current.To = keyFromName(value);
    else if(strcmp(key, "hold") == 0)
        state->Current.Hold = keyFromName(value);
    else if(strcmp(key, "commit") == 0)
        state->Current.Commit = keyFromName(value);
    else if(strcmp(key, "trigger_mod") == 0)
        state->Current.TriggerMod = modifierFromName(value);
}

bool configLoad(const char *path, RuleSet *out) {
    ConfigParseState state;

    memset(&state, 0, sizeof state);
    memset(out, 0, sizeof *out);
    out->Enabled = true;
    out->ShowTray = true;
    state.Set = out;

    if(!iniParseFile(path, handleEntry, &state)) {
#ifdef __APPLE__
        out->UseMacLayout = true;
#else
        ruleSetDefaults(out);
#endif
        return false;
    }

    flushCurrentRule(&state);
    return true;
}

bool configWriteDefaults(const char *path) {
    FILE *file;

    if(!ensureParentDirectory(path)) return false;

    file = platformFileOpen(path, "w");
    if(file == NULL) return false;

    fputs(DEFAULT_CONFIG_TEXT, file);
    fclose(file);
    return true;
}
