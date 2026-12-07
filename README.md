# hhkb-daemon-c

A background key remapping daemon for the HHKB layout. Every
mapping is read from a plain `config.ini` and can be reloaded without restarting.

HHKB 배열에 맞춰 키를 다시 매핑하는 상주 데몬. 매핑은 전부
`config.ini` 에서 읽고, 재시작 없이 다시 불러올 수 있다.

[English](#english) · [한국어](#한국어)

---

## English

### Default mappings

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

### Configuration

[`config.example.ini`](config.example.ini) in this repository is the template — it is the
exact file the daemon writes on first run, and a test keeps the two from drifting apart.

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

Set `tray = false` to hide the tray icon. The quit, toggle and reload menu live only on
that icon, so once it is hidden the daemon runs with remapping always on and no way to
stop it from the UI. Task Manager can still end the process. The logon task restarts it
within a minute, and the next logon starts it again.

Key names are `a`–`z`, `0`–`9`, `f1`–`f12`, and names like `caps_lock`, `tab`, `enter`,
`left_alt`, `right_ctrl`, `left_meta`, `hangul` (see [KeyName.c](src/core/KeyName.c) for
the full list). `trigger_mod` is one of `ctrl` / `alt` / `shift` / `meta`.

`ime_toggle`, `meta` and `app_switch_mod` are resolved by the platform, so the same
config file works on both Windows and macOS.

| Name | Windows | macOS |
|---|---|---|
| `ime_toggle` | `VK_HANGUL` | input source switch shortcut |
| `meta` | Windows key | Command |
| `app_switch_mod` | Alt | Command |

### Limitations

- On macOS the daemon needs Accessibility permission (System Settings > Privacy &
  Security > Accessibility). Without it the event tap cannot be created and the daemon
  exits. It prompts for the permission on first run.
- `ime_toggle` on macOS cycles to the next keyboard input source rather than sending a
  key. With two sources installed, such as ABC and a Korean layout, that is the
  English-Korean toggle.
- Caps Lock on macOS is intercepted through the event tap. A keyboard that toggles Caps
  Lock in firmware may not honour this.
- While a window running elevated (UAC) has focus, UIPI prevents a normal-privilege hook
  from seeing its keystrokes. Running the daemon as administrator resolves this.
- Some antivirus/EDR products flag low-level keyboard hooks as suspicious.

---

## 한국어

### 기본 매핑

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

### 설정

저장소의 [`config.example.ini`](config.example.ini) 가 템플릿이다. 데몬이 첫 실행 때 만들어
내는 파일과 같은 내용이고, 둘이 어긋나지 않도록 테스트로 묶어 뒀다.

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

`tray = false` 로 두면 트레이 아이콘을 숨긴다. 종료, 토글, 다시 읽기 메뉴는 그 아이콘에만
있어서, 숨기면 리매핑이 항상 켜진 채로 돌고 창에서 끌 방법이 없다. 작업 관리자로는 끝낼 수
있지만, 로그온 작업이 1분 안에 다시 띄우고 다음 로그온 때도 다시 뜬다.

키 이름은 `a`–`z`, `0`–`9`, `f1`–`f12` 와 `caps_lock`, `tab`, `enter`, `left_alt`,
`right_ctrl`, `left_meta`, `hangul` 같은 이름을 쓴다 (전체 목록은
[KeyName.c](src/core/KeyName.c)). `trigger_mod` 는 `ctrl` / `alt` / `shift` / `meta`.

`ime_toggle`, `meta`, `app_switch_mod` 는 플랫폼이 해석하는 이름이라, 같은 설정 파일을
Windows 와 macOS 에서 그대로 쓸 수 있다.

| 이름 | Windows | macOS |
|---|---|---|
| `ime_toggle` | `VK_HANGUL` | 입력 소스 전환 단축키 |
| `meta` | 윈도우 키 | Command |
| `app_switch_mod` | Alt | Command |

### 제약

- macOS 는 손쉬운 사용 권한이 필요하다 (시스템 설정 > 개인정보 보호 및 보안 > 손쉬운 사용).
  권한이 없으면 이벤트 탭을 만들 수 없어 데몬이 종료된다. 첫 실행 때 권한을 요청한다.
- macOS 의 `ime_toggle` 은 키를 보내지 않고 다음 키보드 입력 소스로 넘어간다. ABC 와 한국어
  배열처럼 소스가 둘이면 이것이 한영 전환이다.
- macOS 의 Caps Lock 은 이벤트 탭으로 가로챈다. Caps Lock 을 펌웨어에서 처리하는 키보드는
  이게 안 먹을 수 있다.
- UAC 로 승격된 창에 포커스가 있으면 UIPI 때문에 일반 권한 프로세스의 훅이 그 창의 키 입력을
  가로채지 못한다. 데몬을 관리자 권한으로 실행하면 해결된다.
- 일부 백신/EDR 은 저수준 키보드 훅을 의심스러운 행위로 볼 수 있다.
