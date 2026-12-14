[CmdletBinding()]
param([ValidateRange(1,2147483647)][int[]]$Compare,[switch]$Body101)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$folder=if($Body101){'Shore101A'}else{'Shore100A'}
$out=(New-Item -ItemType Directory -Force -Path "$root/Saved/$folder").FullName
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
    $tests=[ordered]@{Core="$PSScriptRoot/Core.c";Match="$PSScriptRoot/Match.c"}
    if($Body101){$tests.Body101="$PSScriptRoot/../Body101/Core.c"}
    foreach($test in $tests.Keys){
        & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 "/Fo$out/$test.obj" "/Fe$out/$test.exe" $tests[$test]
        if($LASTEXITCODE){throw "Shore $test compilation failed"}
        & "$out/$test.exe"
        if($LASTEXITCODE){throw "Shore $test regression"}
    }
    if($Compare){
        & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 "/Fo$out/Compare.obj" "/Fe$out/Compare.exe" "$PSScriptRoot/Compare.c"
        if($LASTEXITCODE){throw 'Comparison compilation failed'}
        foreach($seed in $Compare){
            & "$out/Compare.exe" $seed > "$out/Compare-$seed.csv"
            if($LASTEXITCODE){throw "Comparison failed in sea $seed"}
        }
    }
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
}
