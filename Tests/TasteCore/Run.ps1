[CmdletBinding()]
param([switch]$Frozen)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$out=Join-Path $root "Saved/TasteCore/$([guid]::NewGuid().ToString('N'))"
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
    $common='/nologo','/O2','/cgthreads1','/fp:strict','/MD','/utf-8','/WX'
    Write-Output "MSVC $ver, SDK $sdk, scratch $out"
    & $compiler @common /std:c++17 /EHsc /W4 /c "$PSScriptRoot/Contract.cpp"
    if($LASTEXITCODE){throw 'Taste ABI compilation failed'}
    & $compiler @common /TC /std:c11 /c "$root/LumenCore/LumenCore.c"
    if($LASTEXITCODE){throw 'Native compilation failed'}
    & $compiler /nologo /FeContract.exe Contract.obj LumenCore.obj
    if($LASTEXITCODE){throw 'Taste ABI link failed'}
    & ./Contract.exe
    if($LASTEXITCODE){throw 'Taste ABI failed'}

    # Compare to an isolated research DLL. A shallow checkout can still
    # use the checked-in pilot and its six historical endpoints.
    $studyRoot=$root
    $studyFolder='LumenCore'
    if($Frozen){
        $studyFolder='Bridge'
        $studyRoot=(New-Item -ItemType Directory -Path Baseline).FullName
        $revision='9599316819df4835498236972e090ef75a2927a6'
        & git -C $root archive --format=tar "--output=$out/Baseline.tar" $revision -- Bridge/Core Bridge/LumenCore.c 'Bridge/*.inc' Source/ThirdParty/Lumen Tests/Lab.h Tests/MealCore Tests/FoodCatalogue/Examples.h
        if($LASTEXITCODE){throw 'Cannot export the frozen study'}
        & tar.exe -xf Baseline.tar -C $studyRoot
        if($LASTEXITCODE){throw 'Cannot extract the frozen study'}
        Write-Output "Frozen reference $revision"
    }
    & "$studyRoot/Tests/MealCore/Patch.ps1" -Out "$out/Study"
    # The scratch generator and its include root come from the same revision.
    $include="$studyRoot/$studyFolder"
    & $compiler @common /TC /std:c11 /LD "/I$out/Study/$studyFolder" "/I$out/Study" "/I$studyRoot" "/I$include" "/I$include/Core" /FeStudy.dll "$PSScriptRoot/Study.c"
    if($LASTEXITCODE){throw 'Isolated study compilation failed'}
    & $compiler @common /TC /std:c11 "/I$root" /FeParity.exe "$PSScriptRoot/Parity.c" /link Study.lib
    if($LASTEXITCODE){throw 'Taste parity compilation failed'}
    & ./Parity.exe
    if($LASTEXITCODE){throw 'Taste parity regression'}
    $rows=Import-Csv -LiteralPath Stops.csv
    $active=Import-Csv -LiteralPath "$root/Tests/MealCore/Expected.csv" | Where-Object {$_.arm -eq '2'}
    if($rows.Count -ne 6 -or $active.Count -ne 6){throw 'Missing taste checkpoint'}
    foreach($row in $rows){
        $match=@($active | Where-Object {$_.seed -eq $row.seed -and $_.tick -eq $row.tick})
        if($match.Count -ne 1){throw 'Missing study checkpoint'}
        foreach($key in 'hash','tide','rng','blueprint','eaten','pushes','gain','loss','zero','absorbed'){
            if($row.$key -cne $match[0].$key){throw "Study mismatch $key at $($row.seed) tick $($row.tick)"}
        }
    }
    $actual=(Get-Content -Raw -LiteralPath Stops.csv).Replace([string][char]13,'')
    $expected=(Get-Content -Raw -LiteralPath "$PSScriptRoot/Stops.csv").Replace([string][char]13,'')
    if($actual -cne $expected){throw 'Native taste checkpoints changed'}
    Write-Output 'PASS six study endpoints'
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
