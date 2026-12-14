[CmdletBinding()]
param(
    [ValidateSet('Fixtures','Pilot','Survey')][string]$Phase='Fixtures',
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$PilotTag='Pilot',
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
    if($Phase -eq 'Survey'){
        $pilot=Join-Path $root "Saved/MealField/$PilotTag"
        Push-Location -LiteralPath $pilot
        try {
            & node "$PSScriptRoot/Checks.cjs" Verify
            if($LASTEXITCODE){throw 'Could not verify pilot inputs'}
            Copy-Item -LiteralPath ./Field.exe,./Reference.dll,./Passed.txt -Destination $out
        } finally {Pop-Location}
        $seal=Get-Content -LiteralPath ./Passed.txt
        if($seal[0] -ne (Get-FileHash ./Field.exe).Hash -or $seal[1] -ne (Get-FileHash ./Reference.dll).Hash){
            throw 'Pilot binary changed'
        }
        $job=Start-Process -FilePath "$out/Field.exe" -ArgumentList Survey -PassThru -WindowStyle Hidden -RedirectStandardOutput "$out/Run.log" -RedirectStandardError "$out/Error.log"
        if(!$job.WaitForExit(1170000)){
            $job.Kill()
            $job.WaitForExit()
            throw 'Incomplete history at survey limit'
        }
        if($job.ExitCode){throw "Survey failed. See $out/Error.log"}
        return
    }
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
    if($Phase -eq 'Pilot'){
        & "$root/Tests/MealCore/Patch.ps1" -Out $out
        & $compiler @flags /LD /FeReference.dll "$root/Tests/MealCore/Reference.c"
        if($LASTEXITCODE){throw 'Reference library build failed'}
        & $compiler @flags "/I$out" "/I$root" "/I$root/Bridge" "/I$root/Bridge/Core" /FeField.exe "$PSScriptRoot/Field.c" /link Reference.lib
        if($LASTEXITCODE){throw 'Native field reader build failed'}
        & ./Field.exe Pilot
        if($LASTEXITCODE){throw 'Native pilot failed'}
        & node "$PSScriptRoot/Checks.cjs" Seal
        if($LASTEXITCODE){throw 'Pilot analysis failed'}
    }
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
