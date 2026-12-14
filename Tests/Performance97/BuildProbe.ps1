# Compile a timing-only target against the same library. Keep all hooks,
# binary substitutions and measurements inside the scratch tree.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Windows,[string]$Engine='C:/Program Files/Epic Games/UE_5.8',
      [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Tag='Probe97',[switch]$Draw,[switch]$Reuse)
. "$PSScriptRoot/Session.ps1"
$src="$root\Saved\$Tag"
$target=if($Reuse){"$src/Reuse/Windows"}elseif($Draw){"$src/Draw/Windows"}else{"$src/Windows"}
$module="$src/Source/Lumenlife"
$stage="$module/Landfall.cpp"
if($Reuse){
    if($Draw -or !(Test-Path "$src/Draw/Windows/Lumenlife") -or (Test-Path $target)){
        throw 'Run the buffer experiment once after the drawing breakdown'
    }
    . "$PSScriptRoot/ReuseHooks.ps1"
}elseif($Draw){
    if(!(Test-Path "$module/Probe.inl") -or !(Test-Path "$src/Windows/Lumenlife") -or (Test-Path $target)){
        throw 'Run the drawing breakdown once after building the engine probe'
    }
    . "$PSScriptRoot/DrawHooks.ps1"
}else{
    New-Item -ItemType Directory $src | Out-Null
    if(!(Test-Path "$root/Source/ThirdParty/Lumen/LumenCore.lib")){throw 'BuildCore -Test must run before the probe'}
    Copy-Item -LiteralPath "$root/Source","$root/Config","$root/Lumenlife.uproject" -Recurse -Destination $src
    Copy-Item "$PSScriptRoot/Probe.inl" $module
    Edit-Once "$module/Lumenlife.Build.cs" '"RenderCore"' '"RenderCore","RHI"'
    Edit-Once $stage '#include "UnrealClient.h"' @'
#include "UnrealClient.h"
#include "RenderTimer.h"
#include "DynamicRHI.h"
#include "HAL/PlatformMemory.h"
#include "Misc/ScopeExit.h"
#include "PlaceView.h"
#include "DistrictPanel.h"
#include "SiblingComparison.h"
'@
    Edit-Once $stage 'const float Dt=FMath::Clamp(DeltaSeconds,.0001f,.25f);' @'
    const float Dt=FMath::Clamp(DeltaSeconds,.0001f,.25f);
#include "Probe.inl"
'@
    Edit-Once $stage 'else if(!PrimeLeft)TestFrame(Dt);' 'else if(!PrimeLeft&&!Profiling)TestFrame(Dt);'

    Edit-Once $stage 'if(!bProof&&!bWalkthrough&&(!bBench||bLiveTrial)&&!QuietReturn)HearContact(Dt);' @'
const double SoundStart97=Now97();
    if(!bProof&&!bWalkthrough&&(!bBench||bLiveTrial)&&!QuietReturn)HearContact(Dt);
'@
    Edit-Once $stage 'if(!bProof&&!bWalkthrough&&!bBench&&!QuietReturn){' @'
Audio97=(Now97()-SoundStart97)*1000.;
    if(!bProof&&!bWalkthrough&&!bBench&&!QuietReturn){
'@
    Edit-Once $stage '&&(!OpeningFrame||Genesis>=0.))Advance(SeaStep);' @'
&&(!OpeningFrame||Genesis>=0.)){
        const double Start97=Now97();
        Advance(SeaStep);
        Clock97=(Now97()-Start97)*1000.;
    }
'@

    # Measure actual allocated capacities, including retained slack.
    Edit-Once "$module/LifeLedger.h" 'int32 Num() const{return Rows.Num();}' @'
int32 Num() const{return Rows.Num();}
    uint64 LedgerBytes() const{return Rows.GetAllocatedSize();}
'@
    Edit-Once "$module/LumeClock.h" 'int32 Present() const{return ll_tick(Active.GetData());}' @'
int32 Present() const{return ll_tick(Active.GetData());}
    // Since 10.1 the family ledger replaces the separate portrait cache.
    uint64 PortraitBytes() const{return 0;}
    uint64 RewindBytes() const{
        uint64 Bytes=Rewind.GetAllocatedSize();
        for(const auto& Stamp:Rewind)Bytes+=Stamp.Data.GetAllocatedSize()+sizeof(LLHistory);
        return Bytes;
    }
'@
}
$keys='DOTNET_CLI_TELEMETRY_OPTOUT','DOTNET_NOLOGO','DOTNET_CLI_HOME','TEMP','TMP'
$original=@{}
foreach($key in $keys){$original[$key]=[Environment]::GetEnvironmentVariable($key,'Process')}
try {
    $env:DOTNET_CLI_TELEMETRY_OPTOUT='1'
    $env:DOTNET_NOLOGO='1'
    $env:DOTNET_CLI_HOME="$src/Intermediate/DotNet"
    $env:TEMP=(New-Item -ItemType Directory "$src/Intermediate/Temp" -Force).FullName
    $env:TMP=$env:TEMP
    & "$Engine/Engine/Build/BatchFiles/Build.bat" Lumenlife Win64 Shipping "-Project=$src/Lumenlife.uproject" "-Log=$src/Build.log" -WaitMutex -NoHotReloadFromIDE -NoUBTMakefiles "-UBARootDir=$src/Intermediate/UBA" "-UBAHost=127.0.0.1" -UBADisableRemote -MaxParallelActions=4
    if($LASTEXITCODE){throw 'Probe build failed'}
} finally {
    foreach($key in $keys){[Environment]::SetEnvironmentVariable($key,$original[$key],'Process')}
}

$copy=New-Item -ItemType Directory "$target/Lumenlife"
foreach($dir in 'Binaries','Content'){
    Copy-Item -LiteralPath "$Windows/Lumenlife/$dir" -Destination $copy.FullName -Recurse
}
Copy-Item -LiteralPath "$Windows/Engine" -Destination "$target" -Recurse
$rel='Binaries/Win64/Lumenlife-Win64-Shipping.exe'
Copy-Item -LiteralPath "$src/$rel" -Destination "$target/Lumenlife/$rel" -Force
Get-FileHash -LiteralPath "$target/Lumenlife/$rel" | Select-Object -ExpandProperty Hash
