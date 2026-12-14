# Build the actual game clock and its file adapter in a fresh, empty directory.
[CmdletBinding()]
param([ValidateSet('All','Saves','Family','Line','Forms','Long')][string]$Phase='All')
$ErrorActionPreference='Stop'
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$pf=[Environment]::GetFolderPath('ProgramFilesX86')
$vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if(!$vs){throw 'Install MSVC Desktop C++'}
$version=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
$vc="$vs/VC/Tools/MSVC/$version"
$kits="$pf/Windows Kits/10"
$sdk=Get-ChildItem "$kits/Include" -Directory | Where-Object {Test-Path "$($_.FullName)/ucrt/stdio.h"} | Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
if(!$sdk){throw 'Install Windows SDK'}
$run=New-Item -ItemType Directory -Path "$root/Saved/BlueprintReplay/Run-$([guid]::NewGuid().ToString('N').Substring(0,10))"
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
    # This unit includes the current core and exposes its RNG and byte hash for the archived checks.
    & $cl /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /c "/I$root" /FoCore.obj "$root/Tests/Performance107/Core.c"
    if($LASTEXITCODE){throw 'Core compilation failed'}
    & $cl /nologo /std:c++17 /EHsc /O2 /fp:strict /MD /utf-8 /W4 /WX /Iinclude "/I$root/Source/ThirdParty/Lumen" "/I$root/Source/Lumenlife" /FeReplay.exe "$PSScriptRoot/Replay.cpp" Core.obj Crypt32.lib
    if($LASTEXITCODE){throw 'Replay compilation failed'}
    & ./Replay.exe $Phase | Tee-Object -FilePath Replay.log
    if($LASTEXITCODE){throw 'Blueprint replay check failed'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
