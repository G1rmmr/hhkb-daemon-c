<#
.SYNOPSIS
  hhkb-daemon 프로세스를 종료하고 시작프로그램 바로가기와 설치 폴더를 제거합니다.
  설정 파일(%APPDATA%\hhkb-daemon)은 -RemoveConfig 를 줄 때만 삭제합니다.
#>
param(
    [switch]$RemoveConfig
)

$ErrorActionPreference = 'SilentlyContinue'

$installDir = Join-Path $env:LOCALAPPDATA 'hhkb-daemon'
$shortcutPath = Join-Path ([Environment]::GetFolderPath('Startup')) 'hhkb-daemon.lnk'

Get-Process -Name 'hhkb-daemon' | Stop-Process -Force
Remove-Item -Path $shortcutPath -Force
Remove-Item -Path $installDir -Recurse -Force

if ($RemoveConfig) {
    Remove-Item -Path (Join-Path $env:APPDATA 'hhkb-daemon') -Recurse -Force
}

Write-Host '제거 완료. 키 매핑은 즉시 원래대로 돌아갑니다.' -ForegroundColor Green
