[CmdletBinding()]
param(
    [ValidateSet('Fixtures','Pilot','Survey','Check')][string]$Phase='Fixtures',
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$PilotTag='Pilot',
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag=[guid]::NewGuid().ToString('N')
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
if(!$PSBoundParameters.ContainsKey('Tag') -and $Phase -ne 'Fixtures'){
    $Tag=if($Phase -eq 'Check'){'Survey'}else{$Phase}
}
$out=Join-Path $root "Saved/TasteField/$Tag"
if($Phase -eq 'Check'){
    Push-Location -LiteralPath $out
    try {
        & node "$PSScriptRoot/Check.cjs" Survey
        if($LASTEXITCODE){throw 'Production records failed'}
    } finally {Pop-Location}
    return
}
$null=New-Item -ItemType Directory -Path $out
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
Push-Location -LiteralPath $out
try {
    if($Phase -eq 'Survey'){
        Push-Location -LiteralPath "$root/Saved/TasteField/$PilotTag"
        try {
            & node "$PSScriptRoot/Check.cjs" Verify
            if($LASTEXITCODE){throw 'Pilot seal failed'}
            Copy-Item -LiteralPath ./Replay.exe,./Passed.txt -Destination $out
        } finally {Pop-Location}
        if((Get-FileHash ./Replay.exe).Hash -ne (Get-Content ./Passed.txt -Raw).Trim()){
            throw 'Changed comparison executable'
        }
        $job=Start-Process -FilePath "$out/Replay.exe" -ArgumentList Survey -PassThru -WindowStyle Hidden -RedirectStandardOutput "$out/Run.log" -RedirectStandardError "$out/Error.log"
        if(!$job.WaitForExit(1170000)){
            $job.Kill()
            $job.WaitForExit()
            throw 'Incomplete comparison at run limit'
        }
        if($job.ExitCode){throw "Production comparison failed. See $out/Error.log"}
        & node "$PSScriptRoot/Check.cjs" Survey
        if($LASTEXITCODE){throw 'Production records failed'}
        return
    }
    & node "$PSScriptRoot/Pins.cjs"
    if($LASTEXITCODE){throw 'Historical expectations failed'}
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
    $flags='/nologo','/TC','/std:c11','/O2','/cgthreads1','/fp:strict','/MD','/utf-8','/W3','/WX','/D_CRT_SECURE_NO_WARNINGS','/I.'
    Write-Output "MSVC $ver SDK $sdk, output $Tag"
    & $compiler @flags "/I$root" /FeFixture.exe "$PSScriptRoot/Fixture.c" "$PSScriptRoot/Digest.c" /link bcrypt.lib
    if($LASTEXITCODE){throw 'Digest fixture build failed'}
    & ./Fixture.exe
    if($LASTEXITCODE){throw 'Constructed digest fixture failed'}
    & $compiler @flags /wd4244 "/I$root" /FeReplay.exe "$PSScriptRoot/Replay.c" "$PSScriptRoot/Digest.c" /link bcrypt.lib
    if($LASTEXITCODE){throw 'Production comparison build failed'}
    & ./Replay.exe Pilot
    if($LASTEXITCODE){throw 'Production pilot failed'}
    if($Phase -eq 'Pilot'){
        & node "$PSScriptRoot/Check.cjs" Seal
        if($LASTEXITCODE){throw 'Pilot comparison failed'}
    } else {
        & node "$PSScriptRoot/Check.cjs" Pilot
        if($LASTEXITCODE){throw 'Pilot comparison failed'}
        & node "$PSScriptRoot/Check.cjs" Archive
        if($LASTEXITCODE){throw 'Stored production results failed'}
    }
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
