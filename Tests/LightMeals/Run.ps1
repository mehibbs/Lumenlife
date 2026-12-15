[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$run=[Guid]::NewGuid().ToString('N').Substring(0,12)
$out=(New-Item -ItemType Directory -Path "$root/Saved/LightMeals/$run").FullName
Write-Output "Light meals in Saved/LightMeals/$run"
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
    $cc="$vc/bin/Hostx64/x64/cl.exe"
    $flags='/nologo','/O2','/cgthreads1','/fp:strict','/MD','/utf-8','/WX'
    Write-Output "MSVC $ver, Windows SDK $sdk"
    & $cc @flags /TC /std:c11 /W4 /FeContractC.exe "$PSScriptRoot/Contract.c"
    if($LASTEXITCODE){throw 'C11 contract compilation failed'}
    & ./ContractC.exe
    if($LASTEXITCODE){throw 'C11 contract failed'}
    & $cc @flags /TP /std:c++17 /EHsc /W4 /FeContractCpp.exe "$PSScriptRoot/Contract.c"
    if($LASTEXITCODE){throw 'C++17 contract compilation failed'}
    & ./ContractCpp.exe
    if($LASTEXITCODE){throw 'C++17 contract failed'}
    & $cc @flags /TC /std:c11 /LD /FeReference.dll "$root/Tests/FoodCatalogue/Reference.c"
    if($LASTEXITCODE){throw 'Reference compilation failed'}

    & "$PSScriptRoot/Prepare.ps1" -Out $out
    & $cc @flags /TC /std:c11 /I. "/I$root/LumenCore" "/I$root/LumenCore/Core" /FePilot.exe "$PSScriptRoot/Pilot.c" /link Reference.lib
    if($LASTEXITCODE){throw 'Meal pilot compilation failed'}
    & ./Pilot.exe
    if($LASTEXITCODE){throw 'Meal pilot failed'}

    $prior=Import-Csv -LiteralPath "$root/Notes/Data/11.0/Field/Growth/Audit.csv" |
        Where-Object {$_.rules -eq '110' -and $_.seed -in '71001','71038','71013' -and $_.tick -in '1920','9600'}
    $actual=Import-Csv -LiteralPath Stops.csv
    if($prior.Count -ne 6 -or $actual.Count -ne 6){throw 'Missing historical stops'}
    foreach($stop in $prior){
        $match=@($actual | Where-Object {$_.seed -eq $stop.seed -and $_.tick -eq $stop.tick})
        if($match.Count -ne 1){throw "Missing or duplicate stop $($stop.seed) at $($stop.tick)"}
        foreach($key in $match[0].PSObject.Properties.Name){
            if($match[0].$key -cne $stop.$key){throw "$($stop.seed) at $($stop.tick) mismatch in $key"}
        }
    }
    Write-Output 'PASS six rule 110 historical stops'
    & node "$PSScriptRoot/Check.cjs"
    if($LASTEXITCODE){throw 'Independent meal verification failed'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
