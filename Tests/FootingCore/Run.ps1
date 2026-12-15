[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$out=(New-Item -ItemType Directory -Force -Path "$root/Saved/Shore104A").FullName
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
try {
    $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    $cc="$vc/bin/Hostx64/x64/cl.exe"
    $flags='/nologo','/O2','/cgthreads1','/fp:strict','/MD','/utf-8','/WX'
    & $cc @flags /TC /std:c11 /c "/Fo$out/Bridge.obj" "$root/LumenCore/LumenCore.c"
    if($LASTEXITCODE){throw 'Native bridge compilation failed'}
    & $cc @flags /std:c++17 /EHsc /W4 "/Fo$out/Contract.obj" "/Fe$out/Contract.exe" "$PSScriptRoot/Contract.cpp" /link "$out/Bridge.obj"
    if($LASTEXITCODE){throw 'Footing contract failed to link'}
    & "$out/Contract.exe"
    if($LASTEXITCODE){throw 'Footing contract regression'}
    & $cc @flags /TC /std:c11 "/Fo$out/Core.obj" "/Fe$out/Core.exe" "$PSScriptRoot/Core.c"
    if($LASTEXITCODE){throw 'Footing fixture compilation failed'}
    & "$out/Core.exe"
    if($LASTEXITCODE){throw 'Footing fixture regression'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
}
