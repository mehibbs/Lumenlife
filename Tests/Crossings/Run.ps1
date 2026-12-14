[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$out=(New-Item -ItemType Directory -Force -Path "$root/Saved/Shore104I").FullName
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
    foreach($language in 'C','Cpp'){
        $mode=if($language -eq 'C'){'/TC','/std:c11'}else{'/TP','/std:c++17','/EHsc'}
        & $cc @flags @mode /W4 "/Fo$out/Banks$language.obj" "/Fe$out/Banks$language.exe" "$PSScriptRoot/Banks.c"
        if($LASTEXITCODE){throw "Bank fixture compilation failed for $language"}
        & "$out/Banks$language.exe"
        if($LASTEXITCODE){throw "Bank fixture failed for $language"}
    }
    & $cc @flags /TC /std:c11 "/Fo$out/Crossings.obj" "/Fe$out/Crossings.exe" "$PSScriptRoot/Crossings.c"
    if($LASTEXITCODE){throw 'Crossing fixture compilation failed'}
    & "$out/Crossings.exe" | Tee-Object -FilePath "$out/Checks.txt"
    if($LASTEXITCODE){throw 'Crossing fixture failed'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
}
