#include <windows.h>
#include <shellapi.h>

#include "Platform.h"

#define TRAY_MESSAGE (WM_APP + 1)
#define MENU_TOGGLE 1
#define MENU_RELOAD 2
#define MENU_EXIT 3

static const wchar_t WINDOW_CLASS_NAME[] = L"HhkbDaemonTrayWindow";

static UINT TaskbarCreatedMessage;
static HWND TrayWindow;
static HMENU TrayMenu;
static NOTIFYICONDATAW TrayIcon;
static TrayCallbacks Callbacks;
static bool TrayEnabled;

static void showMenu(HWND window) {
    POINT cursor;

    GetCursorPos(&cursor);
    CheckMenuItem(TrayMenu, MENU_TOGGLE,
                  MF_BYCOMMAND | (TrayEnabled ? MF_CHECKED : MF_UNCHECKED));

    /* A tray popup only dismisses on an outside click while its owner window
       holds the foreground, and needs a dummy message to release it again. */
    SetForegroundWindow(window);
    TrackPopupMenu(TrayMenu, TPM_RIGHTBUTTON, cursor.x, cursor.y, 0, window, NULL);
    PostMessageW(window, WM_NULL, 0, 0);
}

static LRESULT CALLBACK trayWindowProc(HWND window, UINT message,
                                       WPARAM wparam, LPARAM lparam) {
    /* Explorer restarting wipes every tray icon and announces it with this
       registered message. Without re-adding, the daemon keeps running with no
       icon and no way left to reach its menu. */
    if(TaskbarCreatedMessage != 0 && message == TaskbarCreatedMessage &&
       TrayIcon.hWnd != NULL) {
        Shell_NotifyIconW(NIM_ADD, &TrayIcon);
        return 0;
    }

    switch(message) {
    case TRAY_MESSAGE:
        if(LOWORD(lparam) == WM_RBUTTONUP || LOWORD(lparam) == WM_LBUTTONUP) showMenu(window);
        return 0;

    case WM_COMMAND:
        switch(LOWORD(wparam)) {
        case MENU_TOGGLE:
            Callbacks.OnToggle(!TrayEnabled);
            return 0;
        case MENU_RELOAD:
            Callbacks.OnReload();
            return 0;
        case MENU_EXIT:
            Callbacks.OnExit();
            return 0;
        default:
            return 0;
        }

    default:
        return DefWindowProcW(window, message, wparam, lparam);
    }
}

static bool createWindow(void) {
    WNDCLASSEXW windowClass;

    TaskbarCreatedMessage = RegisterWindowMessageW(L"TaskbarCreated");

    ZeroMemory(&windowClass, sizeof windowClass);
    windowClass.cbSize = sizeof windowClass;
    windowClass.lpfnWndProc = trayWindowProc;
    windowClass.hInstance = GetModuleHandleW(NULL);
    windowClass.lpszClassName = WINDOW_CLASS_NAME;

    if(RegisterClassExW(&windowClass) == 0) return false;

    TrayWindow = CreateWindowExW(0, WINDOW_CLASS_NAME, WINDOW_CLASS_NAME, 0, 0, 0, 0, 0,
                                 NULL, NULL, windowClass.hInstance, NULL);
    return TrayWindow != NULL;
}

static void createMenu(void) {
    TrayMenu = CreatePopupMenu();
    AppendMenuW(TrayMenu, MF_STRING, MENU_TOGGLE, L"리매핑 사용");
    AppendMenuW(TrayMenu, MF_STRING, MENU_RELOAD, L"설정 다시 읽기");
    AppendMenuW(TrayMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(TrayMenu, MF_STRING, MENU_EXIT, L"종료");
}

bool trayCreate(const TrayCallbacks *callbacks, bool enabled) {
    Callbacks = *callbacks;
    TrayEnabled = enabled;

    if(!createWindow()) return false;

    createMenu();

    ZeroMemory(&TrayIcon, sizeof TrayIcon);
    TrayIcon.cbSize = sizeof TrayIcon;
    TrayIcon.hWnd = TrayWindow;
    TrayIcon.uID = 1;
    TrayIcon.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    TrayIcon.uCallbackMessage = TRAY_MESSAGE;
    TrayIcon.hIcon = LoadIconW(NULL, IDI_APPLICATION);
    lstrcpynW(TrayIcon.szTip, L"hhkb-daemon", ARRAYSIZE(TrayIcon.szTip));

    /* At logon the daemon beats Explorer to the desktop, and there is no
       taskbar to take the icon yet. That failure is expected and temporary:
       Explorer announces itself with TaskbarCreated once it is up, and the
       window proc adds the icon then. Only a missing window is fatal here. */
    Shell_NotifyIconW(NIM_ADD, &TrayIcon);
    return true;
}

void traySetEnabled(bool enabled) { TrayEnabled = enabled; }

void trayDestroy(void) {
    if(TrayWindow == NULL) return;

    Shell_NotifyIconW(NIM_DELETE, &TrayIcon);
    DestroyMenu(TrayMenu);
    DestroyWindow(TrayWindow);
    UnregisterClassW(WINDOW_CLASS_NAME, GetModuleHandleW(NULL));
    TrayMenu = NULL;
    TrayWindow = NULL;
}
