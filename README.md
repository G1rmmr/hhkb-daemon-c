# hhkb-daemon-c

A background key remapping daemon for the HHKB layout. Every
mapping is read from a plain `config.ini` and can be reloaded without restarting.

HHKB 배열에 맞춰 키를 다시 매핑하는 상주 데몬. 매핑은 전부
`config.ini` 에서 읽고, 재시작 없이 다시 불러올 수 있다.

[English](#english) · [한국어](#한국어)

---

## English

### Windows default mappings

These are what you get out of the box. They are not baked into the binary — they are the
contents of the `config.ini` that is written on first run, and you can change any of them.
See [Configuration](#configuration).

| Input | Result |
|---|---|
| Caps Lock | Hangul/English toggle (Caps Lock itself never turns on) |
| Left Alt | Windows key (right Alt stays Alt) |
| Ctrl + Tab | Alt-Tab task switcher. Hold Ctrl and tap Tab to move, release Ctrl to confirm |

Ctrl itself is passed through, so shortcuts like `Ctrl+C` and `Ctrl+V` are unaffected.
In exchange, `Ctrl+Tab` no longer switches browser tabs.

Right-click the tray icon for **리매핑 사용** (enable remapping), **설정 다시 읽기**
(reload config) and **종료** (quit).

### Build

```
cmake --preset win-vs
cmake --build --preset win-vs
ctest --preset win-vs
```

The `win-ninja` preset is faster if you are in a Developer PowerShell for VS 2022.
On macOS use the `macos` preset. No Visual Studio solution is checked in — it is only
a build artifact under `build/`.

### Install

```
powershell -ExecutionPolicy Bypass -File scripts\install.ps1
```

This builds, installs to `%LOCALAPPDATA%\hhkb-daemon`, registers a scheduled task named
`hhkb-daemon` that runs at logon with no delay, and launches the daemon. Administrator
rights are not required. Remove it with `scripts\uninstall.ps1`.

A Startup folder shortcut is not used: Explorer only runs those once the desktop is
ready, which leaves a minute or two after logon with no remapping at all. The task
starts the daemon before Explorer, so the tray icon appears a moment later than the
remapping does. The daemon adds it when Explorer announces the taskbar.

Add `-ConfigPath` to point the logon task at your own config file:

```
powershell -ExecutionPolicy Bypass -File scripts\install.ps1 -ConfigPath D:\dotfiles\hhkb.ini
```

### macOS setup

Build with CMake, Ninja and the Xcode Command Line Tools:

```sh
cmake --preset macos
cmake --build --preset macos
ctest --preset macos
sh scripts/install.sh
```

The installer puts the app in `~/Applications` and registers a user LaunchAgent.
In **System Settings → Privacy & Security**, grant the installed app **Accessibility**
and **Input Monitoring**, then start it again. To remove it, run
`sh scripts/uninstall.sh`. It keeps your `config.ini`.

The default on new installations is the MirKey layout:

| Input | Result |
|---|---|
| Caps Lock | Native macOS input-source switching. Enable the Caps Lock option in Keyboard → Text Input → Edit |
| Left Ctrl + shortcut | Command + shortcut |
| Left Ctrl + Left/Right | Option + Left/Right. Shift extends the selection |
| Left Ctrl + Tab | Command + Tab. Shift reverses direction. Release Ctrl to confirm |
| Left Option | Native Option |
| Finder Left Ctrl + N | New folder |
| Finder F2 | Rename the selected item |
| Left Ctrl + Left Option + Escape | Pause remapping. Resume from the menu bar |

Supported terminal apps keep native Control, and recognized remote-desktop
and VM clients receive native input. App detection uses the foreground app's
bundle ID and applies across attached keyboards.

An existing INI stays in rules mode. To adopt the MirKey layout, add this
section to your macOS INI and select **설정 다시 읽기** in the menu bar:

```ini
[macos]
layout = mirkey
```

`layout = rules` selects the original `[rule]` entries. `enabled` and `tray`
still apply in both modes.

### Configuration

[`config.example.ini`](config.example.ini) is the Windows template and an example of
rules mode on macOS.

By default the daemon reads and writes:

| OS | Path |
|---|---|
| Windows | `%APPDATA%\hhkb-daemon\config.ini` |
| macOS | `~/Library/Application Support/hhkb-daemon/config.ini` |

Note this file lives outside the repository and only appears after the first run. On
Windows, `%APPDATA%` sits under the hidden `AppData` folder, so type the path into the
Explorer address bar rather than clicking down to it.

To use a different file, pass `--config` (or `-c`):

```
hhkb-daemon.exe --config D:\dotfiles\hhkb.ini
```

The path may be anywhere you can write to. If it does not exist yet, the daemon creates it
from the same template, so this doubles as a way to generate a fresh config somewhere you
can actually see.

Rules are read from the chosen file at startup and again on every reload. The built-in
defaults are only a fallback for when the file is absent — in that case the daemon writes
a fresh one, so deleting the file regenerates it.

After editing, use **설정 다시 읽기** in the tray menu to apply the change without
restarting. A malformed rule is dropped on its own; the remaining rules still load, so a
typo will not take the daemon down.

Which key maps to which, the kind of each rule, the trigger modifier, and the global
on/off switch all come from this file. Only the behaviour of the three rule kinds
themselves lives in code.

| kind | Meaning | Required fields |
|---|---|---|
| `tap` | Send `to` once on press, swallow the original | `from`, `to` |
| `hold` | Hold `to` down while `from` is held, swallow the original | `from`, `to` |
| `latch` | Hold `hold` down while `trigger_mod` is held; on release send `commit`, then let go | `from`, `trigger_mod`, `hold`, `commit` (optional) |

```ini
[general]
enabled = true
tray    = true

[rule]
kind = tap
from = caps_lock
to   = ime_toggle

[rule]
kind = hold
from = left_alt
to   = meta

[rule]
kind        = latch
from        = tab
trigger_mod = ctrl
hold        = app_switch_mod
commit      = enter
```

Set `tray = false` to hide the tray or menu-bar icon and its controls. On Windows,
the logon task restarts the daemon within a minute if Task Manager ends it.

Key names are `a`–`z`, `0`–`9`, `f1`–`f12`, and names like `caps_lock`, `tab`, `enter`,
`left_alt`, `right_ctrl`, `left_meta`, `hangul` (see [KeyName.c](src/core/KeyName.c) for
the full list). `trigger_mod` is one of `ctrl` / `alt` / `shift` / `meta`.

`ime_toggle`, `meta` and `app_switch_mod` are resolved by the platform, so the same
config file works on both Windows and macOS.

| Name | Windows | macOS |
|---|---|---|
| `ime_toggle` | `VK_HANGUL` | select the next input source in rules mode |
| `meta` | Windows key | Command |
| `app_switch_mod` | Alt | Command |

### Limitations

- On macOS a rebuilt ad-hoc signed bundle may need permission again. Secure input
  can block global remapping.
- The macOS rules-mode action `ime_toggle` cycles through input sources. With ABC
  and a Korean source installed, it toggles between English and Korean.
- While a window running elevated (UAC) has focus, UIPI prevents a normal-privilege hook
  from seeing its keystrokes. Running the daemon as administrator resolves this.
- Some antivirus/EDR products flag low-level keyboard hooks as suspicious.

---

## 한국어

### Windows 기본 매핑

설치 직후 상태일 뿐, 실행 파일에 박혀 있는 값이 아니다. 첫 실행 때 만들어지는
`config.ini` 의 내용이고 전부 바꿀 수 있다. [설정](#설정) 참고.

| 입력 | 동작 |
|---|---|
| Caps Lock | 한/영 전환 (Caps Lock 자체는 켜지지 않음) |
| 좌측 Alt | 윈도우 키 (우측 Alt 는 그대로 Alt) |
| Ctrl + Tab | Alt-Tab 작업 전환. Ctrl 을 누른 채 Tab 반복, Ctrl 을 떼면 확정 |

Ctrl 키 자체는 그대로 통과하므로 `Ctrl+C`, `Ctrl+V` 같은 단축키는 영향을 받지 않는다.
대신 브라우저의 `Ctrl+Tab` 탭 전환은 더 이상 동작하지 않는다.

트레이 아이콘을 우클릭하면 **리매핑 사용** 토글, **설정 다시 읽기**, **종료** 를 쓸 수 있다.

### 빌드

```
cmake --preset win-vs
cmake --build --preset win-vs
ctest --preset win-vs
```

Developer PowerShell for VS 2022 를 쓴다면 `win-ninja` 프리셋이 더 빠르다. macOS 는
`macos` 프리셋을 쓴다. Visual Studio 솔루션은 저장소에 두지 않는다 — `build/` 아래
생성물일 뿐이다.

### 설치

```
powershell -ExecutionPolicy Bypass -File scripts\install.ps1
```

빌드, `%LOCALAPPDATA%\hhkb-daemon` 설치, 지연 없는 로그온 작업(`hhkb-daemon`) 등록,
실행까지 한다. 관리자 권한은 필요 없다. 제거는 `scripts\uninstall.ps1`.

시작프로그램 폴더를 쓰지 않는 이유는, Explorer 가 데스크톱을 다 띄운 뒤에야 그 항목들을
실행해서 로그온 후 1~2분 동안 키 매핑이 하나도 먹지 않기 때문이다. 작업 스케줄러 쪽은
Explorer 보다 먼저 데몬을 띄우므로, 트레이 아이콘만 조금 늦게 나타난다. Explorer 가
작업 표시줄 생성을 알릴 때 데몬이 아이콘을 붙인다.

`-ConfigPath` 를 주면 로그온 작업이 그 설정 파일을 쓰도록 등록한다.

```
powershell -ExecutionPolicy Bypass -File scripts\install.ps1 -ConfigPath D:\dotfiles\hhkb.ini
```

### macOS 설치와 매핑

CMake, Ninja, Xcode Command Line Tools가 필요하다.

```sh
cmake --preset macos
cmake --build --preset macos
ctest --preset macos
sh scripts/install.sh
```

설치 스크립트가 `~/Applications`에 앱을 복사하고 로그인 자동 실행을 등록한다.
**시스템 설정 → 개인정보 보호 및 보안**에서 설치한 앱에 **손쉬운 사용**과
**입력 모니터링** 권한을 준 뒤 다시 실행한다. `sh scripts/uninstall.sh`로 제거할 수
있으며 기존 `config.ini`는 보존한다.

새 설정 파일은 MirKey 배열을 기본으로 쓴다.

| 입력 | 동작 |
|---|---|
| Caps Lock | macOS 기본 한/영 전환. **키보드 → 텍스트 입력 → 편집**에서 Caps Lock 전환 옵션을 켠다 |
| 왼쪽 Ctrl + 일반 키 | Command 단축키 |
| 왼쪽 Ctrl + ←/→ | 단어 단위 이동. Shift를 함께 누르면 선택 |
| 왼쪽 Ctrl + Tab | 앱 전환. Shift로 역방향, Ctrl을 떼면 확정 |
| 왼쪽 Option | 기본 Option |
| Finder 왼쪽 Ctrl + N | 새 폴더 |
| Finder F2 | 선택 항목 이름 변경 |
| 왼쪽 Ctrl + 왼쪽 Option + Esc | 리매핑 일시정지. 메뉴 막대에서 다시 켤 수 있다 |

Terminal, iTerm2 등 인식하는 터미널에서는 Ctrl이 그대로 동작한다. 인식하는 원격
데스크톱과 가상 머신 앱에서는 입력을 그대로 보낸다. 포커스된 앱의 번들 ID를 기준으로
판별하며 연결된 모든 키보드에 적용된다.

기존 INI는 규칙 모드로 동작한다. Mac의 기존 `config.ini`에서 아래 설정을 추가한
뒤 메뉴 막대의 **설정 다시 읽기**를 선택하면 MirKey 배열을 쓸 수 있다.

```ini
[macos]
layout = mirkey
```

`layout = rules`로 설정하면 기존 `[rule]`을 사용한다. `enabled`와 `tray`는 두 모드 모두 적용된다.

### 설정

[`config.example.ini`](config.example.ini)는 Windows 기본값과 macOS 규칙 모드의 예시다.

기본 경로는 다음과 같다.

| OS | 경로 |
|---|---|
| Windows | `%APPDATA%\hhkb-daemon\config.ini` |
| macOS | `~/Library/Application Support/hhkb-daemon/config.ini` |

이 파일은 저장소 밖에 있고 첫 실행 이후에야 생긴다. Windows 에서는 `%APPDATA%` 가 숨김
폴더인 `AppData` 아래라, 탐색기에서 클릭해 내려가지 말고 주소창에 경로를 직접 치는 게 빠르다.

다른 파일을 쓰려면 `--config` (짧게는 `-c`) 로 넘긴다.

```
hhkb-daemon.exe --config D:\dotfiles\hhkb.ini
```

쓸 수 있는 위치면 어디든 된다. 파일이 아직 없으면 같은 템플릿으로 만들어 주므로, 눈에 잘 보이는
곳에 설정 파일을 새로 뽑아내는 용도로도 쓸 수 있다.

규칙은 시작할 때와 다시 읽을 때마다 지정된 파일에서 읽는다. 코드에 있는 기본값은 파일이 없을 때
쓰는 폴백일 뿐이고, 그때는 데몬이 파일을 새로 써 두므로 파일을 지우면 기본값으로 되돌아온다.

고친 뒤에는 트레이 메뉴의 **설정 다시 읽기** 로 재시작 없이 반영할 수 있다. 문법이 틀린 규칙은
그 규칙만 버리고 나머지는 살리므로, 오타 하나로 데몬이 죽지 않는다.

어떤 키를 무엇으로 바꿀지, 각 규칙의 종류, 트리거 수식키, 전체 on/off 가 모두 이 파일에서
온다. 코드에 있는 것은 규칙 세 종류의 동작 자체뿐이다.

| kind | 의미 | 필요한 필드 |
|---|---|---|
| `tap` | 누를 때 `to` 를 한 번 보내고 원본은 삼킨다 | `from`, `to` |
| `hold` | 누르고 있는 동안 `to` 를 대신 눌러 두고 원본은 삼킨다 | `from`, `to` |
| `latch` | `trigger_mod` 가 눌린 동안 `hold` 를 붙잡고, 뗄 때 `commit` 후 놓는다 | `from`, `trigger_mod`, `hold`, `commit`(선택) |

```ini
[general]
enabled = true
tray    = true

[rule]
kind = tap
from = caps_lock
to   = ime_toggle

[rule]
kind = hold
from = left_alt
to   = meta

[rule]
kind        = latch
from        = tab
trigger_mod = ctrl
hold        = app_switch_mod
commit      = enter
```

`tray = false`로 두면 트레이 또는 메뉴 막대 아이콘과 그 안의 메뉴를 숨긴다.
Windows에서는 작업 관리자로 프로세스를 끝내도 로그온 작업이 1분 안에 다시 띄운다.

키 이름은 `a`–`z`, `0`–`9`, `f1`–`f12` 와 `caps_lock`, `tab`, `enter`, `left_alt`,
`right_ctrl`, `left_meta`, `hangul` 같은 이름을 쓴다 (전체 목록은
[KeyName.c](src/core/KeyName.c)). `trigger_mod` 는 `ctrl` / `alt` / `shift` / `meta`.

`ime_toggle`, `meta`, `app_switch_mod` 는 플랫폼이 해석하는 이름이라, 같은 설정 파일을
Windows 와 macOS 에서 그대로 쓸 수 있다.

| 이름 | Windows | macOS |
|---|---|---|
| `ime_toggle` | `VK_HANGUL` | 규칙 모드에서 다음 입력 소스 선택 |
| `meta` | 윈도우 키 | Command |
| `app_switch_mod` | Alt | Command |

### 제약

- macOS 앱을 다시 빌드하면 손쉬운 사용이나 입력 모니터링 권한을 다시 줘야 할 수 있다.
  보안 입력이 활성화된 상태에서는 전역 리매핑이 차단될 수 있다.
- macOS 규칙 모드의 `ime_toggle`은 다음 입력 소스를 선택한다. ABC와 한국어 입력 소스를
  쓰면 한/영이 전환된다.
- UAC 로 승격된 창에 포커스가 있으면 UIPI 때문에 일반 권한 프로세스의 훅이 그 창의 키 입력을
  가로채지 못한다. 데몬을 관리자 권한으로 실행하면 해결된다.
- 일부 백신/EDR 은 저수준 키보드 훅을 의심스러운 행위로 볼 수 있다.
