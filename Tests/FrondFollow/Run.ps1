[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$source="$root/Source/Lumenlife"
$out=New-Item -ItemType Directory -Path "$root/Saved/FrondFollow/$([guid]::NewGuid().ToString('N'))"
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
    foreach($name in 'CoreMinimal','Containers/ChunkedArray','Misc/Base64','Misc/CommandLine','Misc/Parse','Misc/Crc','Misc/FileHelper','Misc/Paths','HAL/FileManager'){
        New-Item -ItemType File -Force -Path "include/$name.h" | Out-Null
    }
    # Exercise stage ownership, the chooser and Return with the real clock.
    # The camera proof projects the rendered rib with the actual viewport.
    $stage=Get-Content "$source/FrondFollow.cpp" -Raw
    $first=$stage.IndexOf('LumeWatch::FRun ALumeStage::FrondRun(', [StringComparison]::Ordinal)
    $last=$stage.IndexOf('void ALumeStage::PickSubject(', [StringComparison]::Ordinal)
    if($first -lt 0 -or $last -le $first){throw 'Review the frond adapter boundaries'}
    $stage.Substring($first,$last-$first) | Set-Content -LiteralPath include/FrondStage.inl -Encoding utf8
    Write-Output "MSVC $ver, Windows SDK $sdk, $($out.FullName)"
    $compiler="$vc/bin/Hostx64/x64/cl.exe"
    $flags='/nologo','/O2','/cgthreads1','/fp:strict','/MD','/utf-8'
    & $compiler @flags /TC /std:c11 /c /FoCore.obj "$root/LumenCore/LumenCore.c"
    if($LASTEXITCODE){throw 'Native core compilation failed'}
    & $compiler @flags /std:c++17 /EHsc /W4 /WX /Iinclude "/I$root/Source/ThirdParty/Lumen" "/I$source" `
        /FeFollow.exe "$PSScriptRoot/Follow.cpp" Core.obj Crypt32.lib
    if($LASTEXITCODE){throw 'Frond follow compilation failed'}
    & ./Follow.exe | Tee-Object -FilePath Results.txt
    if($LASTEXITCODE){throw 'Frond follow regression'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
