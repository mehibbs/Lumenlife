[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$out=(New-Item -ItemType Directory -Force -Path "$root/Saved/Growth").FullName
$pf=[Environment]::GetFolderPath('ProgramFilesX86')
$vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if(!$vs){throw 'Install MSVC Desktop C++ tools'}
$ver=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
$vc="$vs/VC/Tools/MSVC/$ver"
$kits="$pf/Windows Kits/10"
$sdk=Get-ChildItem "$kits/Include" -Directory | Where-Object {Test-Path "$($_.FullName)/ucrt/stdio.h"} |
    Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
if(!$sdk){throw 'Install a Windows SDK'}
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
Push-Location -LiteralPath $out
try {
    $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    $compiler="$vc/bin/Hostx64/x64/cl.exe"
    $common='/nologo','/O2','/fp:strict','/MD','/utf-8'
    & $compiler @common /TC /std:c11 /c /FoGeometry.obj "$PSScriptRoot/Geometry.c"
    if($LASTEXITCODE){throw 'Native geometry compilation failed'}
    & $compiler @common /std:c++17 /EHsc /FeGeometry.exe "$PSScriptRoot/Reference.cpp" Geometry.obj
    if($LASTEXITCODE){throw 'C++ geometry compilation failed'}
    & ./Geometry.exe
    if($LASTEXITCODE){throw 'Growth geometry failed'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
