[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$out=(New-Item -ItemType Directory -Force -Path "$root/Saved/JourneySites").FullName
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
    & $cc /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /c "/Fo$out/Bridge.obj" "$root/LumenCore/LumenCore.c"
    if($LASTEXITCODE){throw 'LumenCore compilation failed'}
    & $cc /nologo /std:c++17 /EHsc /O2 /fp:strict /MD /utf-8 /WX "/I$root/Source/ThirdParty/Lumen" "/Fo$out/Sites.obj" "/Fe$out/Sites.exe" "$PSScriptRoot/Journeys.cpp" "$out/Bridge.obj"
    if($LASTEXITCODE){throw 'Native journey fixture compilation failed'}
    & "$out/Sites.exe"
    if($LASTEXITCODE){throw 'Native journey regression'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
}
