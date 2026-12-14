[CmdletBinding()]
param(
    [ValidateSet('Fixtures','Pilot')][string]$Phase='Fixtures',
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag=$Phase
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$out=Join-Path $root "Saved/TipOracle/$Tag"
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
    $core=Get-Content -LiteralPath "$root/Bridge/LumenCore.c" -Raw
    $engine=Get-Content -LiteralPath "$root/Bridge/Core/engine.c" -Raw
    $material=Get-Content -LiteralPath "$root/Bridge/Core/materials.h" -Raw
    $material=Add-OracleObservation $material 'static float materials_drag(Mote *a){' @'
static void observe_turn(const Mote *a);
static void before_pull(const Mote *a);
static void after_pull(const Mote *a);
static float materials_drag(Mote *a){
    observe_turn(a);
'@
    $material=Add-OracleObservation $material 'mat_haul(a);' 'before_pull(a); mat_haul(a); after_pull(a);'
    $engine=Add-OracleObservation $engine '#include "materials.h"' $material
    $core=Add-OracleObservation $core '#include "Core/engine.c"' $engine
    [IO.File]::WriteAllText("$out/Observed.h",$core)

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
    & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /W3 /WX /D_CRT_SECURE_NO_WARNINGS /I. /I"$root/Bridge" /I"$root/Bridge/Core" /FeHistory.exe "$PSScriptRoot/History.c"
    if($LASTEXITCODE){throw 'Native reader build failed'}
    $hash=(Get-FileHash -LiteralPath ./History.exe -Algorithm SHA256).Hash
    Write-Output "History SHA-256 $hash"
    if($Phase -eq 'Pilot'){& ./History.exe Pilot}
    else{& ./History.exe}
    if($LASTEXITCODE){throw 'Native comparison failed'}
    & node "$PSScriptRoot/Check.cjs" $Phase
    if($LASTEXITCODE){throw 'Historical check failed'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
