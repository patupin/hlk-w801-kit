<#
.SYNOPSIS
    Sets up WM IoT SDK build environment in the current PowerShell session.

.DESCRIPTION
    Adds toolchain / cmake / ninja / python / ccache of the WinnerMicro
    "WM IoT SDK CLI compile suite" to PATH and sets WM_IOT_SDK_PATH,
    PYTHONPATH and CCACHE_DIR.

    Dot-source this script, so the variables stay in your session:

        . .\scripts\env.ps1 -SdkPath "C:\wm\wm_iot_sdk"

.PARAMETER WmCli
    Installation directory of WM IoT SDK CLI compile suite.
    Default: D:\winnermicro\wmclics

.PARAMETER SdkPath
    Directory with WM IoT SDK sources (must contain tools\wm\wm.py).
    Default: C:\wm\wm_iot_sdk
#>
[CmdletBinding()]
param(
    [string]$WmCli  = "D:\winnermicro\wmclics",
    [string]$SdkPath = "C:\wm\wm_iot_sdk"
)

$ErrorActionPreference = "Stop"

if (-not (Test-Path (Join-Path $WmCli "python\python.exe"))) {
    throw "WM CLI compile suite not found in '$WmCli' (no python\python.exe). Pass -WmCli <path>."
}
if (-not (Test-Path (Join-Path $SdkPath "tools\wm\wm.py"))) {
    throw "WM IoT SDK not found in '$SdkPath' (no tools\wm\wm.py). Pass -SdkPath <path>."
}

$toolDirs = @(
    (Join-Path $WmCli "cmake\bin"),
    (Join-Path $WmCli "ninja"),
    (Join-Path $WmCli "python"),
    (Join-Path $WmCli "python\Scripts"),
    (Join-Path $WmCli "toolchain\csky-elfabiv2-tools\bin"),
    (Join-Path $WmCli "ccache")
)

foreach ($dir in $toolDirs) {
    if (Test-Path $dir) {
        $env:PATH = "$dir;$env:PATH"
    }
}

$env:PYTHONPATH      = Join-Path $WmCli "python\lib\site-packages"
$env:WM_IOT_SDK_PATH = (Resolve-Path $SdkPath).Path
$env:CCACHE_DIR      = Join-Path $WmCli "ccache\cache"

Write-Host "WM_IOT_SDK_PATH : $env:WM_IOT_SDK_PATH"
Write-Host "WM CLI suite    : $WmCli"
Write-Host "python          : $((Get-Command python     -ErrorAction SilentlyContinue).Source)"
Write-Host "cmake           : $((Get-Command cmake      -ErrorAction SilentlyContinue).Source)"
Write-Host "ninja           : $((Get-Command ninja      -ErrorAction SilentlyContinue).Source)"
Write-Host "ccache          : $((Get-Command ccache     -ErrorAction SilentlyContinue).Source)"
Write-Host "toolchain gcc   : $((Get-Command csky-elfabiv2-gcc -ErrorAction SilentlyContinue).Source)"
