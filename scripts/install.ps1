<#
.SYNOPSIS
  hhkb-daemon 을 빌드해 %LOCALAPPDATA%\hhkb-daemon 에 설치하고, 로그온 시 자동 실행되도록
  시작프로그램 폴더에 바로가기를 만든 뒤 실행합니다. 관리자 권한은 필요 없습니다.

.PARAMETER Preset
  사용할 CMake 구성 프리셋. 기본값은 일반 PowerShell 에서도 동작하는 win-vs 입니다.
  Developer PowerShell for VS 2022 에서는 win-ninja 를 쓰는 편이 빠릅니다.

.PARAMETER ConfigPath
  사용할 설정 파일 경로. 생략하면 %APPDATA%\hhkb-daemon\config.ini 를 씁니다.
  지정하면 시작프로그램 바로가기와 즉시 실행 모두 이 경로를 쓰도록 --config 를 붙입니다.
#>
param(
    [string]$Preset = 'win-vs',
    [string]$ConfigPath
)

$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$installDir = Join-Path $env:LOCALAPPDATA 'hhkb-daemon'
$exeName = 'hhkb-daemon.exe'

Write-Host "[1/4] 빌드 중... (preset: $Preset)" -ForegroundColor Cyan
cmake --preset $Preset
cmake --build --preset $Preset

$built = Get-ChildItem -Path (Join-Path $root "build\$Preset") -Filter $exeName -Recurse |
    Select-Object -First 1
if (-not $built) {
    throw "빌드 결과물을 찾을 수 없습니다: build\$Preset\**\$exeName"
}

Write-Host "[2/4] 설치 폴더로 복사 중... ($installDir)" -ForegroundColor Cyan
New-Item -ItemType Directory -Force -Path $installDir | Out-Null

$running = Get-Process -Name 'hhkb-daemon' -ErrorAction SilentlyContinue
if ($running) {
    Write-Host "  실행 중인 데몬을 종료합니다." -ForegroundColor Yellow
    $running | Stop-Process -Force
    Start-Sleep -Milliseconds 300
}

Copy-Item -Path $built.FullName -Destination $installDir -Force

$arguments = ''
if ($ConfigPath) {
    $arguments = "--config `"$ConfigPath`""
}

Write-Host "[3/4] 시작프로그램 바로가기 생성 중..." -ForegroundColor Cyan
$shortcutPath = Join-Path ([Environment]::GetFolderPath('Startup')) 'hhkb-daemon.lnk'
$shell = New-Object -ComObject WScript.Shell
$shortcut = $shell.CreateShortcut($shortcutPath)
$shortcut.TargetPath = Join-Path $installDir $exeName
$shortcut.Arguments = $arguments
$shortcut.WorkingDirectory = $installDir
$shortcut.WindowStyle = 7
$shortcut.Description = 'hhkb-daemon keyboard remapping daemon'
$shortcut.Save()

Write-Host "[4/4] 데몬 실행 중..." -ForegroundColor Cyan
if ($arguments) {
    Start-Process -FilePath (Join-Path $installDir $exeName) -ArgumentList '--config', $ConfigPath
} else {
    Start-Process -FilePath (Join-Path $installDir $exeName)
}

Write-Host ''
Write-Host '설치 완료.' -ForegroundColor Green
Write-Host "  실행 파일: $installDir\$exeName"
Write-Host "  바로가기 : $shortcutPath"
if ($ConfigPath) {
    Write-Host "  설정 파일: $ConfigPath (첫 실행 시 자동 생성)"
} else {
    Write-Host "  설정 파일: $env:APPDATA\hhkb-daemon\config.ini (첫 실행 시 자동 생성)"
}
