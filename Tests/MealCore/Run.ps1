[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$out=Join-Path $root "Saved/MealCore/$([guid]::NewGuid().ToString('N'))"
New-Item -ItemType Directory -Path $out | Out-Null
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
    $common='/nologo','/TC','/std:c11','/O2','/cgthreads1','/fp:strict','/MD','/utf-8','/WX'
    Write-Output "MSVC $ver, SDK $sdk, scratch $out"
    & $compiler @common /W4 "/I$root" /FeContract.exe "$PSScriptRoot/Contract.c"
    if($LASTEXITCODE){throw 'Meal ABI build failed'}
    & ./Contract.exe
    if($LASTEXITCODE){throw 'Meal ABI check failed'}
    & "$PSScriptRoot/Patch.ps1" -Out $out
    & $compiler @common /LD /FeReference.dll "$PSScriptRoot/Reference.c"
    if($LASTEXITCODE){throw 'Native reference build failed'}
    & $compiler @common "/I$out" "/I$root" "/I$root/LumenCore" "/I$root/LumenCore/Core" /FePilot.exe "$PSScriptRoot/Pilot.c" /link Reference.lib
    if($LASTEXITCODE){throw 'Meal pilot build failed'}
    & ./Pilot.exe
    if($LASTEXITCODE){throw 'Meal pilot failed'}
    foreach($file in 'Stops.csv','Supply.csv'){
        $observed=(Get-Content -LiteralPath $file -Raw).Replace([string][char]13,'')
        $archive=(Get-Content -LiteralPath "$root/Notes/Data/11.2/Meals/$file" -Raw).Replace([string][char]13,'')
        if($observed -cne $archive){throw "Rule 110 differs from the archived $file"}
    }
    Write-Output 'PASS six historical stops and three supply accounts'
    $pilot=(Get-Content -LiteralPath Pilot.csv -Raw).Replace([string][char]13,'')
    $expected=(Get-Content -LiteralPath "$PSScriptRoot/Expected.csv" -Raw).Replace([string][char]13,'')
    if($pilot -cne $expected){throw 'Meal pilot outcome or metadata changed'}
    Write-Output 'PASS all 18 balanced, marker and functional checkpoints'
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
