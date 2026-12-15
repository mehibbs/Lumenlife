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
    # Keep a second, unmodified core with its own static storage. Only the
    # comparison entry point is exported. No snapshots go to disk.
    & $compiler @common /TC /std:c11 /c /FoGeometry.obj "$PSScriptRoot/Geometry.c"
    if($LASTEXITCODE){throw 'Native reference compilation failed'}
    & $compiler @common /std:c++17 /EHsc /LD /FeReference.dll "$PSScriptRoot/Reference.cpp" Geometry.obj
    if($LASTEXITCODE){throw 'C++ reference compilation failed'}

    # As in Tests/Body, instrument an isolated copy. Keep the actual grid,
    # decision, pickup, cost and haul implementations in the experiment.
    New-Item -ItemType Directory -Force -Path Core | Out-Null
    Copy-Item -LiteralPath "$root/LumenCore/LumenCore.c" -Destination .
    Copy-Item -LiteralPath "$root/LumenCore/Core/engine.c" -Destination Core
    $code=Get-Content -Raw -LiteralPath "$root/LumenCore/Core/materials.h"
    $hooks=[ordered]@{
        '/* TEST:hand-definition */'='static float fixture_radius(const Mote *,float);
static void fixture_before_drag(Mote *);
static void mat_hand(const Mote *,float *,float *);
#define mat_hand original_hand'
        '/* TEST:hand-defined */'='#undef mat_hand'
        '/* TEST:nearest-definition */'='static int mat_nearest(Mote *,float,float *,float *);
#define mat_nearest original_nearest'
        '/* TEST:nearest-defined */'='#undef mat_nearest'
        '/* TEST:pickup-sense */'='pickup=fixture_radius(a,pickup);'
        '/* TEST:before-drag */'='fixture_before_drag(a);'
    }
    foreach($anchor in $hooks.Keys){
        if([regex]::Matches($code,[regex]::Escape($anchor)).Count -ne 1){throw "Review growth fixture hook $anchor"}
        $code=$code.Replace($anchor,$hooks[$anchor])
    }
    Set-Content -LiteralPath Core/materials.h -Encoding utf8 -Value $code
    & $compiler @common /std:c11 /I. "/I$root/LumenCore" "/I$root/LumenCore/Core" /FeGrowth.exe "$PSScriptRoot/Growth.c" Reference.lib
    if($LASTEXITCODE){throw 'Growth fixture compilation failed'}
    & ./Growth.exe
    if($LASTEXITCODE){throw 'Growth fixture failed'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
