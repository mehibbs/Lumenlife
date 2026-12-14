# Standalone clock with the actual native library and isolated save files.
[CmdletBinding()]
param([ValidateSet('Pilot','Long')][string]$Phase='Pilot')
$ErrorActionPreference='Stop'
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$pf=[Environment]::GetFolderPath('ProgramFilesX86')
$vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if(!$vs){throw 'Install MSVC Desktop C++'}
$version=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
$vc="$vs/VC/Tools/MSVC/$version"
$kits="$pf/Windows Kits/10"
$sdk=Get-ChildItem "$kits/Include" -Directory | Where-Object {Test-Path "$($_.FullName)/ucrt/stdio.h"} |
    Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
if(!$sdk){throw 'Install Windows SDK'}
$run=New-Item -ItemType Directory -Path "$root/Saved/TasteReplay/Run-$([guid]::NewGuid().ToString('N').Substring(0,10))"
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
Push-Location -LiteralPath $run.FullName
try {
    $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    foreach($name in 'CoreMinimal','Containers/ChunkedArray','Misc/Base64','Misc/CommandLine','Misc/Parse','Misc/Crc','Misc/FileHelper','Misc/Paths','HAL/FileManager'){
        New-Item -ItemType File -Force -Path "include/$name.h" | Out-Null
    }
    Write-Output "MSVC $version, Windows SDK $sdk, $($run.FullName)"
    $cl="$vc/bin/Hostx64/x64/cl.exe"
    $common='/nologo','/O2','/cgthreads1','/fp:strict','/MD','/utf-8','/WX'
    & $cl @common /TC /std:c11 /c "/I$root" /FoCore.obj "$root/Tests/Performance107/Core.c"
    if($LASTEXITCODE){throw 'Taste core compilation failed'}
    & $cl @common /std:c++17 /EHsc /W4 /Iinclude "/I$root/Source/ThirdParty/Lumen" "/I$root/Source/Lumenlife" /FeReplay.exe "$PSScriptRoot/Replay.cpp" Core.obj Crypt32.lib
    if($LASTEXITCODE){throw 'Taste clock compilation failed'}
    & ./Replay.exe $Phase | Tee-Object -FilePath Replay.log
    if($LASTEXITCODE){throw 'Taste save or replay mismatch'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
