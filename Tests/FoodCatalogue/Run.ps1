[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$run=[Guid]::NewGuid().ToString('N').Substring(0,12)
$out=(New-Item -ItemType Directory -Path "$root/Saved/FoodCatalogue/$run").FullName
Write-Output "Food fixtures in Saved/FoodCatalogue/$run"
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
    $flags='/nologo','/O2','/fp:strict','/MD','/utf-8'
    & $compiler @flags /TC /std:c11 /LD /FeReference.dll "$PSScriptRoot/Reference.c"
    if($LASTEXITCODE){throw 'Reference compilation failed'}
    & $compiler @flags /TC /std:c11 "/I$root/Bridge" /FeControls.exe "$PSScriptRoot/Controls.c" /link Reference.lib
    if($LASTEXITCODE){throw 'Food controls compilation failed'}
    & ./Controls.exe
    if($LASTEXITCODE){throw 'Food controls failed'}

    $archive=Import-Csv -LiteralPath "$root/Notes/Data/10.1/Field/Field.csv" |
        Where-Object {$_.seed -eq '71001' -and $_.tick -eq '1920' -and $_.rules -in '3','100','101'}
    $rows=Import-Csv -LiteralPath Historical.csv
    if($rows.Count -ne 6 -or $archive.Count -ne 3){throw 'Incomplete historical inputs'}
    foreach($old in $archive){
        $match=@($rows | Where-Object {$_.rules -eq $old.rules})
        if($match.Count -ne 1){throw "Expected one row for rule $($old.rules)"}
        foreach($key in $match[0].PSObject.Properties.Name){
            if($match[0].$key -cne $old.$key){throw "Rule $($old.rules) mismatch in $key"}
        }
    }
    Write-Output 'PASS archived 10.1 counts, energy, RNG and component hashes at 1920'
    & $compiler @flags /TP /std:c++17 /EHsc /W4 /WX /FeCatalogue.exe "$PSScriptRoot/Catalogue.cpp"
    if($LASTEXITCODE){throw 'Catalogue reader compilation failed'}
    & ./Catalogue.exe
    if($LASTEXITCODE){throw 'Catalogue reader failed'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
