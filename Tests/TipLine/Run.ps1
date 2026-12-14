[CmdletBinding()]
param()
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
$run=New-Item -ItemType Directory -Path "$root/Saved/TipLine/Run-$([guid]::NewGuid().ToString('N').Substring(0,10))"
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
Push-Location -LiteralPath $run.FullName
try {
    $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    Write-Output "MSVC $version, Windows SDK $sdk, $($run.FullName)"
    $cl="$vc/bin/Hostx64/x64/cl.exe"
    $common='/nologo','/O2','/cgthreads1','/fp:strict','/MD','/utf-8','/WX'
    & $cl @common /TC /std:c11 /c /FoCore.obj "$PSScriptRoot/Core.c"
    if($LASTEXITCODE){throw 'Tip line native reader compilation failed'}
    & $cl @common /std:c++17 /EHsc /W4 /FePilot.exe "$PSScriptRoot/Pilot.cpp" Core.obj
    if($LASTEXITCODE){throw 'Tip line C++ compilation failed'}
    & ./Pilot.exe | Tee-Object -FilePath Pilot.log
    if($LASTEXITCODE){throw 'Tip line replay failed'}
    $audit=Import-Csv "$root/Notes/Data/11.0/Field/Growth/Audit.csv" |
        Where-Object { $_.rules -eq '110' -and $_.seed -in '71001','71013','71038' }
    $stops=Import-Csv Stops.csv
    $columns='seed','rules','tick','hash','tideHash','socialHash','ruleHash','bodyHash','lightHash','rng','epoch','population','births','deaths','serial'
    if($audit.Count -ne 12 -or $stops.Count -ne 12 -or (Compare-Object $audit $stops -Property $columns)){
        throw 'Rule 110 mismatch with the archived growth audit'
    }
    Write-Output 'PASS 12 archived rule 110 checkpoints'
    Import-Csv Examples.csv | Sort-Object { [int]$_.admitted },{ [int]$_.seed },{ [int]$_.id } |
        Export-Csv Transcript.csv -NoTypeInformation -UseQuotes Never
    $actual=(Get-Content -LiteralPath Transcript.csv) -join "`n"
    $expected=(Get-Content -LiteralPath "$PSScriptRoot/Transcript.csv") -join "`n"
    if($actual -cne $expected){throw 'Projected birth transcript changed'}
    Write-Output 'PASS dated projected study transcript'
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
