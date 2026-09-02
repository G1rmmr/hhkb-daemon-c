#include <windows.h>

#include "Platform.h"
#include "KeyWin32.h"

/* Tags every event we inject so the hook can tell our own synthetic keys apart
   from anything else on the system, which LLKHF_INJECTED alone cannot do. */
#define INJECT_SIGNATURE ((ULONG_PTR)0x48484B42u)

static HHOOK Hook;
static Remap *HookedRemap;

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

        event.Key = keyFromVirtualKey(info->vkCode);
        event.IsDown = wparam == WM_KEYDOWN || wparam == WM_SYSKEYDOWN;
        event.IsSelfInjected = info->dwExtraInfo == INJECT_SIGNATURE;

        decision = remapFeed(HookedRemap, event);
        hookEmit(&decision);

        if(decision.Verdict == VERDICT_SWALLOW) return 1;
    }

    return CallNextHookEx(Hook, code, wparam, lparam);
}

bool hookInstall(Remap *remap) {
    HookedRemap = remap;
    Hook = SetWindowsHookExW(WH_KEYBOARD_LL, hookProc, GetModuleHandleW(NULL), 0);
    return Hook != NULL;
}

void hookUninstall(void) {
    if(Hook != NULL) {
        UnhookWindowsHookEx(Hook);
        Hook = NULL;
    }
}
