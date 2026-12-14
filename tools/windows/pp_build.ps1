# Builds GMPiper.dll with CMake (Visual Studio 2022 generator). Usage: pp_build.ps1 -Root <repo folder>
param([string]$Root = (Resolve-Path "$PSScriptRoot\..\..").Path, [string]$Tools = 'C:\SDKs\tools')
$ErrorActionPreference = 'Continue'
$env:MSBUILDDISABLENODEREUSE = '1'  # helper processes that stay would keep the SSH session open
$env:PATH = "$Tools\cmake-4.5.1-windows-x86_64\bin;$Tools\ninja;$env:PATH"
Set-Location "$Root\source\GMPiper_gml\extensions\GMPiper\source"
cmake --preset win-x64-release 2>&1 | Select-Object -Last 6
cmake --build --preset win-x64-release 2>&1 | Select-String -Pattern 'error|warning C|-> |Build succeeded|FAILED' | Select-Object -First 60
Get-ChildItem ..\*.dll | Select-Object Name, Length, LastWriteTime | Format-Table -AutoSize | Out-String
