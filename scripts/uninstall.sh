#!/bin/sh
# LaunchAgent 등록을 해제하고 설치된 앱을 제거한다.
# 설정 파일은 --remove-config 를 줄 때만 삭제한다.
set -u

label="com.hhkb.daemon"
plist="$HOME/Library/LaunchAgents/$label.plist"

launchctl bootout "gui/$(id -u)/$label" 2>/dev/null || true
rm -f "$plist"
rm -rf "$HOME/Applications/hhkb-daemon.app"

if [ "${1:-}" = "--remove-config" ]; then
    rm -rf "$HOME/Library/Application Support/hhkb-daemon"
fi

echo "제거 완료. 키 매핑은 즉시 원래대로 돌아간다."
