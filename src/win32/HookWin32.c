#include <windows.h>

#include "Platform.h"
#include "KeyWin32.h"

/* Tags every event we inject so our own synthetic keys can be told apart from
   other programs' in a key log. The hook itself skips every injected event. */
#define INJECT_SIGNATURE ((ULONG_PTR)0x48484B42u)

/* Windows drops a low-level hook whose callback overruns LowLevelHooksTimeout
   without saying so, leaving the handle looking valid while remapping is dead.
   Nothing reports it, so the only way to notice is to watch for silence. */
#define WATCHDOG_INTERVAL_MS 5000

static HHOOK Hook;
static Remap *HookedRemap;
static UINT_PTR Watchdog;
static unsigned HookCalls;
static unsigned WatchdogSeenCalls;

static void sendKey(Key key, bool isDown) {
    INPUT input;
    UINT virtualKey = virtualKeyFromKey(key);

    if(virtualKey == 0) return;

    ZeroMemory(&input, sizeof input);
    input.type = INPUT_KEYBOARD;
    input.ki.wVk = (WORD)virtualKey;
    input.ki.wScan = (WORD)MapVirtualKeyW(virtualKey, MAPVK_VK_TO_VSC);
    input.ki.dwFlags = isDown ? 0 : KEYEVENTF_KEYUP;
    input.ki.dwExtraInfo = INJECT_SIGNATURE;

    if(virtualKeyIsExtended(virtualKey)) input.ki.dwFlags |= KEYEVENTF_EXTENDEDKEY;

    SendInput(1, &input, sizeof input);
}

void hookEmit(const Decision *decision) {
    for(size_t index = 0; index < decision->SynthCount; ++index) {
        const Synth *synth = &decision->Synths[index];

        if(synth->Kind != SYNTH_UP) sendKey(synth->Key, true);
        if(synth->Kind != SYNTH_DOWN) sendKey(synth->Key, false);
    }
}

static LRESULT CALLBACK hookProc(int code, WPARAM wparam, LPARAM lparam) {
    if(code == HC_ACTION) {
        const KBDLLHOOKSTRUCT *info = (const KBDLLHOOKSTRUCT *)lparam;
        KeyEvent event;
        Decision decision;

        ++HookCalls;

        event.Key = keyFromVirtualKey(info->vkCode);
        event.IsDown = wparam == WM_KEYDOWN || wparam == WM_SYSKEYDOWN;
        /* Only physical keys are remapped. Other programs inject keys too, such
           as the lone Alt tap Zed sends to take the foreground on start, and
           remapping that one to the meta key opens the Start menu. */
        event.IsInjected = (info->flags & LLKHF_INJECTED) != 0;

        decision = remapFeed(HookedRemap, event);
        hookEmit(&decision);

        if(decision.Verdict == VERDICT_SWALLOW) return 1;
    }

    return CallNextHookEx(Hook, code, wparam, lparam);
}

static bool hookArm(void) {
    Hook = SetWindowsHookExW(WH_KEYBOARD_LL, hookProc, GetModuleHandleW(NULL), 0);
    return Hook != NULL;
}

/* A tick that saw no traffic is either an idle stretch, where re-arming cannot
   swallow a keystroke, or a hook that has been dropped. Both want the same. */
static void CALLBACK watchdogProc(HWND window, UINT message, UINT_PTR timer,
                                  DWORD tick) {
    (void)window;
    (void)message;
    (void)timer;
    (void)tick;

    if(HookCalls != WatchdogSeenCalls) {
        WatchdogSeenCalls = HookCalls;
        return;
    }

    if(Hook != NULL) UnhookWindowsHookEx(Hook);

    hookArm();
}

bool hookInstall(Remap *remap) {
    HookedRemap = remap;

    if(!hookArm()) return false;

    Watchdog = SetTimer(NULL, 0, WATCHDOG_INTERVAL_MS, watchdogProc);
    return true;
}

void hookUninstall(void) {
    if(Watchdog != 0) {
        KillTimer(NULL, Watchdog);
        Watchdog = 0;
    }

    if(Hook != NULL) {
        UnhookWindowsHookEx(Hook);
        Hook = NULL;
    }
}
