<#
.SYNOPSIS
    Shows UART output of the board (115200 8N1 by default).

.EXAMPLE
    .\scripts\monitor.ps1 -Port COM9

.NOTES
    Press Ctrl+C to exit.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$Port,

    [int]$Baudrate = 115200,

    [string]$WmCli   = "D:\winnermicro\wmclics",
    [string]$SdkPath = "C:\wm\wm_iot_sdk"
)

$ErrorActionPreference = "Stop"

. (Join-Path $PSScriptRoot "env.ps1") -WmCli $WmCli -SdkPath $SdkPath

& python (Join-Path $env:WM_IOT_SDK_PATH "tools\wm\wm.py") monitor -p $Port -b $Baudrate
