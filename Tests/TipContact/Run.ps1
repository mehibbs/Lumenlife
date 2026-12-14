[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$run=[Guid]::NewGuid().ToString('N').Substring(0,12)
$out=(New-Item -ItemType Directory -Path "$root/Saved/TipContact/$run").FullName
Write-Output "Tip contact fixtures in Saved/TipContact/$run"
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
    $flags='/nologo','/O2','/cgthreads1','/fp:strict','/MD','/utf-8','/WX'
    & $compiler @flags /TC /std:c11 /W4 /FeContact.exe "$PSScriptRoot/Contact.c"
    if($LASTEXITCODE){throw 'C11 compilation failed'}
    & ./Contact.exe
    if($LASTEXITCODE){throw 'C11 contact test failed'}
    & $compiler @flags /TP /std:c++17 /EHsc /W4 /FeReader.exe "$PSScriptRoot/Contact.c"
    if($LASTEXITCODE){throw 'C++17 compilation failed'}
    & ./Reader.exe
    if($LASTEXITCODE){throw 'C++17 contact test failed'}
    & $compiler @flags /TC /std:c11 /FeNative.exe "$PSScriptRoot/Native.c"
    if($LASTEXITCODE){throw 'Native reference compilation failed'}
    & ./Native.exe
    if($LASTEXITCODE){throw 'Native reference comparison failed'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
