[CmdletBinding()]
param([switch]$Find)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$out=(New-Item -ItemType Directory -Force -Path "$root/Saved/Shore103H").FullName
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
    $tests=if($Find){'Finder'}else{'Drift','Obstruction','Gap','Attribution'}
    foreach($test in $tests){
        & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /WX "/Fo$out/$test.obj" "/Fe$out/$test.exe" "$PSScriptRoot/$test.c"
        if($LASTEXITCODE){throw "$test compilation failed"}
        if($Find){
            foreach($seed in 709,71001,71002,71003,71004){
                & "$out/Finder.exe" $seed "$out/Find-$seed.csv"
                if($LASTEXITCODE){throw "Screen comparison failed in $seed"}
            }
        } else {
            & "$out/$test.exe"
            if($LASTEXITCODE){throw "$test fixture failed"}
        }
    }
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
}
