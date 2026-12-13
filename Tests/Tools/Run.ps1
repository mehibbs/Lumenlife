# Standalone C11 fixtures. Use -Encounters for discovery or -At with
# groups of seed,tick,reed,light to replay just the specified records.
[CmdletBinding()]
param([switch]$Encounters,[int[]]$At)
$ErrorActionPreference='Stop'
if($At.Count%4){throw 'Supply groups of seed,tick,reed,light'}
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$dir=New-Item -ItemType Directory -Force -Path "$root/Saved/Shore100B"
$pf=[Environment]::GetFolderPath('ProgramFilesX86')
$vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if(!$vs){throw 'Install MSVC Desktop C++'}
$ver=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
$vc="$vs/VC/Tools/MSVC/$ver"
$kits="$pf/Windows Kits/10"
$sdk=Get-ChildItem "$kits/Include" -Directory | Where-Object {Test-Path "$($_.FullName)/ucrt/stdio.h"} | Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
if(!$sdk){throw 'Install Windows SDK'}
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
Push-Location -LiteralPath $dir.FullName
try {
    $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /W4 /WX /FeGeometry.exe "$PSScriptRoot/Geometry.c"
    if($LASTEXITCODE){throw 'Geometry compilation failed'}
    & ./Geometry.exe
    if($LASTEXITCODE){throw 'Geometry fixture failed'}
    & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /FePractice.exe "$PSScriptRoot/Practice.c"
    if($LASTEXITCODE){throw 'Practice compilation failed'}
    & ./Practice.exe
    if($LASTEXITCODE){throw 'Practice fixture failed'}
    if($Encounters -or $At){
        & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /FeEncounters.exe "$PSScriptRoot/Encounters.c"
        if($LASTEXITCODE){throw 'Encounter compilation failed'}
        & ./Encounters.exe @At
        if($LASTEXITCODE){throw 'Working Shore encounter failed'}
    }
}finally{
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
