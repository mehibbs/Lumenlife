[CmdletBinding()]
param([switch]$CheckLegacy)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$out=New-Item -ItemType Directory -Force -Path "$root/Saved/Shore101E"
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
Push-Location -LiteralPath $out.FullName
try {
    $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    # The same standalone adapters used by the clock and ledger tests.
    foreach($name in 'CoreMinimal','Containers/ChunkedArray','Misc/Base64','Misc/CommandLine','Misc/Parse','Misc/Crc','Misc/FileHelper','Misc/Paths','HAL/FileManager'){
        New-Item -ItemType File -Force -Path "include/$name.h" | Out-Null
    }
    & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /c /FoCore.obj "$root/LumenCore/LumenCore.c"
    if($LASTEXITCODE){throw 'Native core compilation failed'}
    & "$vc/bin/Hostx64/x64/cl.exe" /nologo /std:c++17 /EHsc /O2 /fp:strict /MD /utf-8 /W4 /WX /Iinclude "/I$root/Source/ThirdParty/Lumen" /FeFamily.exe "$PSScriptRoot/Family.cpp" Core.obj Crypt32.lib
    if($LASTEXITCODE){throw 'Family fixture compilation failed'}
    & ./Family.exe
    if($LASTEXITCODE){throw 'Family comparison regression'}
    if($CheckLegacy){
        & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /c /FoEncounter.obj "$root/Tests/ShoreView/Encounter.c"
        if($LASTEXITCODE){throw 'Working Shore v1 fixture compilation failed'}
        & "$vc/bin/Hostx64/x64/cl.exe" /nologo /std:c++17 /EHsc /O2 /fp:strict /MD /utf-8 /W4 /WX "/I$root/Source/ThirdParty/Lumen" /FeObserver.exe "$root/Tests/ShoreView/Observer.cpp" Encounter.obj
        if($LASTEXITCODE){throw 'Working Shore v1 observer compilation failed'}
        & ./Observer.exe
        if($LASTEXITCODE){throw 'Working Shore v1 observer regression'}
    }
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
