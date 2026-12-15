[CmdletBinding()]
param(
    [ValidateSet('Fixtures','Pilot','Survey','Check')][string]$Phase='Fixtures',
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag=$Phase,
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$PilotTag='Pilot'
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
if($Phase -eq 'Check' -and !$PSBoundParameters.ContainsKey('Tag')){$Tag='Survey'}
$out=Join-Path $root "Saved/TipOracle/$Tag"
if($Phase -in 'Survey','Pilot' -and (Test-Path -LiteralPath $out)){throw 'Use a fresh tag for this run'}
if($Phase -eq 'Check' -and !(Test-Path -LiteralPath "$out/Audit.csv")){throw 'Missing survey'}
$null=New-Item -Path $out -ItemType Directory -Force
$oldInc=$env:INCLUDE
$oldLib=$env:LIB

# Make a disposable translation unit with read-only taps at the actual
# post-turn and haul boundaries. Do not rely on end-of-tick survivors.
function Add-OracleObservation([string]$Source,[string]$Match,[string]$Value){
    if($Source.IndexOf($Match) -lt 0 -or $Source.IndexOf($Match) -ne $Source.LastIndexOf($Match)){
        throw "Expected a single observation point at $Match"
    }
    return $Source.Replace($Match,$Value)
}
Push-Location -LiteralPath $out
try {
    if($Phase -in 'Survey','Check'){
        if($Phase -eq 'Survey'){
            $pilot=Join-Path $root "Saved/TipOracle/$PilotTag"
            $verified=(Get-Content -LiteralPath "$pilot/Passed.txt" -Raw).Trim()
            Copy-Item -LiteralPath "$pilot/History.exe" -Destination ./History.exe
            $hash=(Get-FileHash -LiteralPath ./History.exe -Algorithm SHA256).Hash
            if($verified -ne $hash){throw 'Pilot binary changed'}
            Write-Output "Verified pilot SHA-256 $hash"
            $job=Start-Process -FilePath "$out/History.exe" -ArgumentList Survey -PassThru -WindowStyle Hidden -RedirectStandardOutput "$out/Run.log" -RedirectStandardError "$out/Error.log"
            if(!$job.WaitForExit(1470000)){
                $job.Kill()
                $job.WaitForExit()
                throw 'Incomplete survey at the run limit'
            }
            if($job.ExitCode){throw "Survey failed. See $out/Error.log"}
        }
        & node "$PSScriptRoot/Check.cjs" Survey
        if($LASTEXITCODE){throw 'Survey results failed verification'}
        return
    }
    & node "$PSScriptRoot/Check.cjs" Pins
    if($LASTEXITCODE){throw 'Missing or changed historical reference'}
    # The copied engine resolves its quoted materials include beside itself.
    New-Item -ItemType Directory -Path Core -Force | Out-Null
    Copy-Item -LiteralPath "$root/LumenCore/LumenCore.c" -Destination Observed.h
    Copy-Item -LiteralPath "$root/LumenCore/Core/engine.c" -Destination Core
    $material=Get-Content -LiteralPath "$root/LumenCore/Core/materials.h" -Raw
    $material=Add-OracleObservation $material '/* TEST:material-declarations */' @'
static void observe_turn(const Mote *a);
static void before_pull(const Mote *a);
static void after_pull(const Mote *a);
'@
    $material=Add-OracleObservation $material '/* TEST:before-drag */' 'observe_turn(a);'
    $material=Add-OracleObservation $material '/* TEST:before-haul */' 'before_pull(a);'
    $material=Add-OracleObservation $material '/* TEST:after-haul-reed */' 'after_pull(a);'
    [IO.File]::WriteAllText("$out/Core/materials.h",$material)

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
    Write-Output "MSVC $ver, Windows SDK $sdk"
    & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /W3 /WX /D_CRT_SECURE_NO_WARNINGS /I. /I"$root/LumenCore" /I"$root/LumenCore/Core" /FeHistory.exe "$PSScriptRoot/History.c"
    if($LASTEXITCODE){throw 'Native reader build failed'}
    $hash=(Get-FileHash -LiteralPath ./History.exe -Algorithm SHA256).Hash
    Write-Output "History SHA-256 $hash"
    if($Phase -eq 'Pilot'){& ./History.exe Pilot}
    else{& ./History.exe}
    if($LASTEXITCODE){throw 'Native comparison failed'}
    & node "$PSScriptRoot/Check.cjs" $Phase
    if($LASTEXITCODE){throw 'Historical check failed'}
    if($Phase -eq 'Fixtures'){
        & node "$PSScriptRoot/Check.cjs" Archive
        if($LASTEXITCODE){throw 'Stored history failed verification'}
    }
    if($Phase -eq 'Pilot'){Set-Content -LiteralPath ./Passed.txt -Value $hash}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
