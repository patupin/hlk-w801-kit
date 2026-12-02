<#
.SYNOPSIS
    Builds a WM IoT SDK project.

.EXAMPLE
    .\scripts\build.ps1 -Project examples\blink

.EXAMPLE
    .\scripts\build.ps1 -Project examples\blink -Soc w800 -SdkPath C:\wm\wm_iot_sdk
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$Project,

    [ValidateSet("w800", "w801s", "w802", "w803", "w805", "w806")]
    [string]$Soc = "w801s",

    [string]$WmCli   = "D:\winnermicro\wmclics",
    [string]$SdkPath = "C:\wm\wm_iot_sdk",

    # do not run "wm.py set-soc" (it resets project configuration)
    [switch]$SkipSetSoc
)

$ErrorActionPreference = "Stop"

. (Join-Path $PSScriptRoot "env.ps1") -WmCli $WmCli -SdkPath $SdkPath

$projectPath = (Resolve-Path $Project).Path
$wmPy        = Join-Path $env:WM_IOT_SDK_PATH "tools\wm\wm.py"

Push-Location $projectPath
try {
    if (-not $SkipSetSoc) {
        & python $wmPy set-soc $Soc
        if ($LASTEXITCODE -ne 0) { throw "wm.py set-soc failed with exit code $LASTEXITCODE" }
    }

    & python $wmPy build
    if ($LASTEXITCODE -ne 0) { throw "wm.py build failed with exit code $LASTEXITCODE" }
}
finally {
    Pop-Location
}

$img = Get-ChildItem (Join-Path $projectPath "build") -Filter "*.img" -ErrorAction SilentlyContinue |
       Select-Object -First 1

Write-Host ""
Write-Host "Build OK: $projectPath"
if ($img) { Write-Host "Firmware: $($img.FullName) ($($img.Length) bytes)" }
Write-Host "Flash it: .\scripts\flash.ps1 -Project $Project -Port COM9"
