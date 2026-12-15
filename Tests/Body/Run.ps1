[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$dir=(New-Item -ItemType Directory -Force -Path "$root/Saved/Shore100C").FullName
$pf=[Environment]::GetFolderPath('ProgramFilesX86')
$vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if(!$vs){throw 'Install MSVC Desktop C++'}
$ver=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
$vc="$vs/VC/Tools/MSVC/$ver"
$kits="$pf/Windows Kits/10"
$sdk=Get-ChildItem "$kits/Include" -Directory | Where-Object {Test-Path "$($_.FullName)/ucrt/stdio.h"} |
    Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
if(!$sdk){throw 'Install a Windows SDK'}
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
Push-Location -LiteralPath $dir
try {
    $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    # Keep the original hand as an oracle. Redirect just this private copy's
    # sensing, pickup and haul calls to the fixture in Body.c.
    New-Item -ItemType Directory -Force -Path Core | Out-Null
    Copy-Item -LiteralPath "$root/LumenCore/LumenCore.c" -Destination .
    Copy-Item -LiteralPath "$root/LumenCore/Core/engine.c" -Destination Core
    $source=Get-Content -Raw -LiteralPath "$root/LumenCore/Core/materials.h"
    $hooks=[ordered]@{
        '/* TEST:hand-definition */'='static void mat_hand(const Mote *,float *,float *);
#define mat_hand reference_hand'
        '/* TEST:hand-defined */'='#undef mat_hand'
    }
    foreach($anchor in $hooks.Keys){
        if([regex]::Matches($source,[regex]::Escape($anchor)).Count -ne 1){throw "Check hand fixture at $anchor"}
        $source=$source.Replace($anchor,$hooks[$anchor])
    }
    Set-Content -LiteralPath Core/materials.h -Encoding utf8 -Value $source
    & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /I. "/I$root/LumenCore" "/I$root/LumenCore/Core" /FoBody.obj /FeBody.exe "$PSScriptRoot/Body.c"
    if($LASTEXITCODE){throw 'Body fixture compilation failed'}
    & ./Body.exe
    if($LASTEXITCODE){throw 'Body fixture failed'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
