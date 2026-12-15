[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$source="$root/Source/Lumenlife"
$out=New-Item -ItemType Directory -Path "$root/Saved/Observation/$([guid]::NewGuid().ToString('N'))"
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
Push-Location -LiteralPath $out.FullName
try {
    $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    foreach($name in 'CoreMinimal','Containers/ChunkedArray','Misc/Base64','Misc/CommandLine','Misc/Parse','Misc/Crc','Misc/FileHelper','Misc/Paths','HAL/FileManager','InputCoreTypes'){
        New-Item -ItemType File -Force -Path "include/$name.h" | Out-Null
    }
    # Include the real caption reader and the same bounded Places source used in play.
    function Write-ObservationFragment($File,$Pattern,$Output) {
        $code=Get-Content -LiteralPath "$source/$File" -Raw
        $parts=[regex]::Matches($code,"(?ms)$Pattern")
        if($parts.Count -ne 1){throw "Review $File adapter boundaries"}
        $parts[0].Value | Set-Content -LiteralPath "include/$Output" -Encoding utf8
    }
    Write-ObservationFragment Wildlife.cpp '^const TCHAR\* FWildlife::Kind.*?^FString FWildlife::Describe.*?^\}' Captions.inl
    Write-ObservationFragment Places.cpp '^TSharedPtr<FPlaceView> FLumeClock::ReadPlaces\(\) const.*?^\}' ReadPlaces.inl
    Write-Output "MSVC $ver, Windows SDK $sdk, $($out.FullName)"
    $compiler="$vc/bin/Hostx64/x64/cl.exe"
    $flags='/nologo','/O2','/cgthreads1','/fp:strict','/MD','/utf-8'
    & $compiler @flags /TC /std:c11 /c /FoCore.obj "$root/LumenCore/LumenCore.c"
    if($LASTEXITCODE){throw 'Native core compilation failed'}
    & $compiler @flags /std:c++17 /EHsc /W4 /WX /Iinclude "/I$root/Source/ThirdParty/Lumen" "/I$source" `
        /FeObserve.exe "$PSScriptRoot/Observe.cpp" Core.obj Crypt32.lib
    if($LASTEXITCODE){throw 'Observation compilation failed'}
    & ./Observe.exe | Tee-Object -FilePath Results.txt
    if($LASTEXITCODE){throw 'Observation regression'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
