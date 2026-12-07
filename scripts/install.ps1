<#
.SYNOPSIS
  hhkb-daemon 을 빌드해 %LOCALAPPDATA%\hhkb-daemon 에 설치하고, 로그온 직후 바로 실행되도록
  작업 스케줄러에 로그온 트리거 작업을 등록한 뒤 실행합니다. 관리자 권한은 필요 없습니다.

.PARAMETER Preset
  사용할 CMake 구성 프리셋. 기본값은 일반 PowerShell 에서도 동작하는 win-vs 입니다.
  Developer PowerShell for VS 2022 에서는 win-ninja 를 쓰는 편이 빠릅니다.

.PARAMETER ConfigPath
  사용할 설정 파일 경로. 생략하면 %APPDATA%\hhkb-daemon\config.ini 를 씁니다.
  지정하면 로그온 작업과 즉시 실행 모두 이 경로를 쓰도록 --config 를 붙입니다.
#>
param(
    [string]$Preset = 'win-vs',
    [string]$ConfigPath
)

$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$installDir = Join-Path $env:LOCALAPPDATA 'hhkb-daemon'
$exeName = 'hhkb-daemon.exe'
$taskName = 'hhkb-daemon'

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

$exePath = Join-Path $installDir $exeName

Write-Host "[3/4] 로그온 작업 등록 중... ($taskName)" -ForegroundColor Cyan

# 시작프로그램 폴더는 Explorer 가 데스크톱을 다 띄운 뒤에야 항목을 실행한다.
# 로그온과 실제 실행 사이의 그 1~2분 동안은 키 매핑이 하나도 먹지 않으므로,
# 지연이 없는 로그온 트리거 작업으로 바꾸고 예전 바로가기는 지운다.
$legacyShortcut = Join-Path ([Environment]::GetFolderPath('Startup')) 'hhkb-daemon.lnk'
if (Test-Path $legacyShortcut) {
    Remove-Item -Path $legacyShortcut -Force
    Write-Host "  예전 시작프로그램 바로가기를 제거했습니다." -ForegroundColor Yellow
}

if ($ConfigPath) {
    $action = New-ScheduledTaskAction -Execute $exePath -Argument "--config `"$ConfigPath`"" -WorkingDirectory $installDir
} else {
    $action = New-ScheduledTaskAction -Execute $exePath -WorkingDirectory $installDir
}

$userId = "$env:USERDOMAIN\$env:USERNAME"
$trigger = New-ScheduledTaskTrigger -AtLogOn -User $userId
$trigger.Delay = 'PT0S'

# 프로세스가 끝나면(작업 관리자로 강제 종료 포함) 1분 뒤 다시 띄운다.
# 관리자 권한 없는 사용자 프로세스라 종료 자체를 막을 수는 없고, 되살리는 선에서 막는다.
$settings = New-ScheduledTaskSettingsSet -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries `
    -DontStopOnIdleEnd -ExecutionTimeLimit ([TimeSpan]::Zero) -MultipleInstances IgnoreNew `
    -RestartCount 999 -RestartInterval (New-TimeSpan -Minutes 1)
$settings.Priority = 4

# 관리자 권한 없이(RunLevel Limited) 대화형 세션에서 돌아야 트레이 아이콘이 보이고,
# 저권한 창들의 키 입력을 그대로 받는다.
$principal = New-ScheduledTaskPrincipal -UserId $userId -LogonType Interactive -RunLevel Limited

Register-ScheduledTask -TaskName $taskName -Action $action -Trigger $trigger -Settings $settings `
    -Principal $principal -Description 'hhkb-daemon keyboard remapping daemon' -Force | Out-Null

Write-Host "[4/4] 데몬 실행 중..." -ForegroundColor Cyan
if ($ConfigPath) {
    Start-Process -FilePath $exePath -ArgumentList '--config', $ConfigPath
} else {
    Start-Process -FilePath $exePath
}

Write-Host ''
Write-Host '설치 완료.' -ForegroundColor Green
Write-Host "  실행 파일: $exePath"
Write-Host "  자동 실행: 작업 스케줄러 작업 '$taskName' (로그온 시, 지연 없음)"
if ($ConfigPath) {
    Write-Host "  설정 파일: $ConfigPath (첫 실행 시 자동 생성)"
} else {
    Write-Host "  설정 파일: $env:APPDATA\hhkb-daemon\config.ini (첫 실행 시 자동 생성)"
}
