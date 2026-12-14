[CmdletBinding()]
param(
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag=[guid]::NewGuid().ToString('N')
)
$ErrorActionPreference='Stop'
& node "$PSScriptRoot/Margins.cjs"
if($LASTEXITCODE){throw 'Historical food controls failed'}
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$out=Join-Path $root "Saved/MealField/$Tag"
$null=New-Item -ItemType Directory -Path $out
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
Push-Location -LiteralPath $out
try {
    $pf=[Environment]::GetFolderPath('ProgramFilesX86')
    $vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if(!$vs){throw 'Install MSVC C++ tools'}
    $ver=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
    $vc="$vs/VC/Tools/MSVC/$ver"
    $kits="$pf/Windows Kits/10"
    $sdk=Get-ChildItem "$kits/Include" -Directory | Where-Object {Test-Path "$($_.FullName)/ucrt/stdio.h"} |
        Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
    if(!$sdk){throw 'Install Windows SDK'}
    $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    $compiler="$vc/bin/Hostx64/x64/cl.exe"
    $flags='/nologo','/TC','/std:c11','/O2','/cgthreads1','/fp:strict','/MD','/utf-8','/W3','/WX','/wd4244','/D_CRT_SECURE_NO_WARNINGS'
    Write-Output "MSVC $ver SDK $sdk, output $Tag"
    & $compiler @flags "/I$root" /FeFixture.exe "$PSScriptRoot/Fixture.c"
    if($LASTEXITCODE){throw 'Ledger fixture build failed'}
    & ./Fixture.exe
    if($LASTEXITCODE){throw 'Constructed checks failed'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
