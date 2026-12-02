<#
.SYNOPSIS
    Builds (if needed) and flashes a WM IoT SDK project over UART.

.EXAMPLE
    .\scripts\flash.ps1 -Project examples\blink -Port COM9

.EXAMPLE
    .\scripts\flash.ps1 -Project examples\blink -Port COM9 -Erase
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$Project,

    [Parameter(Mandatory = $true)]
    [string]$Port,

    [string]$WmCli   = "D:\winnermicro\wmclics",
    [string]$SdkPath = "C:\wm\wm_iot_sdk",

    # full flash erase before writing
    [switch]$Erase,

    # do not reboot the board after flashing
    [switch]$NoReset
)

$ErrorActionPreference = "Stop"

. (Join-Path $PSScriptRoot "env.ps1") -WmCli $WmCli -SdkPath $SdkPath

$projectPath = (Resolve-Path $Project).Path
$wmPy        = Join-Path $env:WM_IOT_SDK_PATH "tools\wm\wm.py"

$wmArgs = @($wmPy, "flash", "-p", $Port)
if ($Erase)   { $wmArgs += "-e" }
if ($NoReset) { $wmArgs += "-m" }

Push-Location $projectPath
try {
    & python @wmArgs
    if ($LASTEXITCODE -ne 0) { throw "wm.py flash failed with exit code $LASTEXITCODE" }
}
finally {
    Pop-Location
}

Write-Host ""
Write-Host "Flashed. Open monitor: .\scripts\monitor.ps1 -Port $Port"
