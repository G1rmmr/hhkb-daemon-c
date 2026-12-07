#!/bin/sh
# hhkb-daemon 을 빌드해 ~/Applications 에 설치하고 LaunchAgent 로 자동 실행을 등록한다.
# 첫 실행 때 손쉬운 사용 권한을 요청한다. 권한을 허용해야 키 매핑이 동작한다.
set -eu

root=$(cd "$(dirname "$0")/.." && pwd)
app_name="hhkb-daemon.app"
install_dir="$HOME/Applications"
plist="$HOME/Library/LaunchAgents/com.hhkb.daemon.plist"
label="com.hhkb.daemon"

echo "[1/4] 빌드 중..."
cmake --preset macos
cmake --build --preset macos

built=$(find "$root/build/macos" -maxdepth 2 -name "$app_name" -print -quit)
if [ -z "$built" ]; then
    echo "빌드 결과물을 찾을 수 없습니다: $app_name" >&2
    exit 1
fi

echo "[2/4] 설치 폴더로 복사 중... ($install_dir)"
launchctl bootout "gui/$(id -u)/$label" 2>/dev/null || true
mkdir -p "$install_dir"
rm -rf "$install_dir/$app_name"
cp -R "$built" "$install_dir/"

echo "[3/4] LaunchAgent 등록 중..."
mkdir -p "$(dirname "$plist")"
cat > "$plist" <<PLIST
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>Label</key><string>$label</string>
    <key>ProgramArguments</key>
    <array><string>$install_dir/$app_name/Contents/MacOS/hhkb-daemon</string></array>
    <key>RunAtLoad</key><true/>
    <key>KeepAlive</key><false/>
</dict>
</plist>
PLIST

echo "[4/4] 데몬 실행 중..."
launchctl bootstrap "gui/$(id -u)" "$plist"

echo
echo "설치 완료."
echo "  앱      : $install_dir/$app_name"
echo "  LaunchAgent: $plist"
echo "  설정 파일: ~/Library/Application Support/hhkb-daemon/config.ini"
echo "  시스템 설정 > 개인정보 보호 및 보안 > 손쉬운 사용에서 권한을 허용해야 한다."
