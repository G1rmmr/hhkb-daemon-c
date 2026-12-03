<#
.SYNOPSIS
  hhkb-daemon 프로세스를 종료하고 로그온 작업과 설치 폴더를 제거합니다.
  설정 파일(%APPDATA%\hhkb-daemon)은 -RemoveConfig 를 줄 때만 삭제합니다.
#>
param(
    [switch]$RemoveConfig
)

$ErrorActionPreference = 'SilentlyContinue'

$installDir = Join-Path $env:LOCALAPPDATA 'hhkb-daemon'
$legacyShortcut = Join-Path ([Environment]::GetFolderPath('Startup')) 'hhkb-daemon.lnk'

Get-Process -Name 'hhkb-daemon' | Stop-Process -Force
Unregister-ScheduledTask -TaskName 'hhkb-daemon' -Confirm:$false
Remove-Item -Path $legacyShortcut -Force
Remove-Item -Path $installDir -Recurse -Force

if ($RemoveConfig) {
    Remove-Item -Path (Join-Path $env:APPDATA 'hhkb-daemon') -Recurse -Force
}

Write-Host '제거 완료. 키 매핑은 즉시 원래대로 돌아갑니다.' -ForegroundColor Green
