# Prepare a separate Shipping source tree. Only -Build invokes Unreal and
# copies the existing cook. Use a fresh tag under Saved for each build.
[CmdletBinding()]
param(
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag='LiveProbe100',
    [string]$Windows,[string]$Engine='C:/Program Files/Epic Games/UE_5.8',
    [switch]$Build
)
$ErrorActionPreference='Stop'
. "$PSScriptRoot/../Performance97/Session.ps1"
. "$PSScriptRoot/FramesSession.ps1"
if(!$Windows){$Windows="$root/Saved/WithinReach100/Windows"}
if($Build){
    Wait-FrameSlot
    $originalGame=Get-FrameBinary $Windows
    $originalHash=(Get-FileHash -LiteralPath $originalGame).Hash
    if($originalHash -eq $reference96){throw 'Choose the 10.0 Windows cook'}
}
$src=(New-Item -ItemType Directory -Path "$root/Saved/$Tag").FullName
$module="$src/Source/Lumenlife"
$stage="$module/Landfall.cpp"
$revision=git -C $root rev-parse HEAD
if($LASTEXITCODE){throw 'Missing build revision'}
# Local sources supply both readers. Only the copied core gets counter hooks.
Copy-Item -LiteralPath "$root/Source","$root/Config","$root/Lumenlife.uproject" -Destination $src -Recurse
New-Item -ItemType Directory -Path "$src/Bridge/Core" | Out-Null
foreach($dir in 'Bridge','Bridge/Core'){
    Get-ChildItem -LiteralPath "$root/$dir" -File | Where-Object Extension -In '.c','.h','.inc' |
        Copy-Item -Destination "$src/$dir"
}
Copy-Item -LiteralPath "$PSScriptRoot/LiveProbe.inl","$PSScriptRoot/LiveTrace.h" -Destination $module
Edit-Once "$src/Bridge/Core/engine.c" 's.tick++;night=darkness();zone_step();' @'
s.tick++;if(activeContext==live100_world)live100_totals.ticks++;
  night=darkness();zone_step();
'@
Edit-Once "$src/Bridge/Core/engine.c" 'decide(a);' @'
decide(a);
    if(activeContext==live100_world)live100_choice(&live100_totals,s.tick,a->id,(uint)a->neural[0]);
'@
Edit-Once "$module/LifeLedger.h" 'int32 Num() const{return Rows.Num();}' @'
int32 Num() const{return Rows.Num();}
    uint64 ProbeBytes100() const{return Rows.GetAllocatedSize();}
'@
Edit-Once "$module/LumeClock.h" 'int32 Present() const{return ll_tick(Active.GetData());}' @'
int32 Present() const{return ll_tick(Active.GetData());}
    const void* ProbeSource100() const{return Source().GetData();}
    // From 10.1 the ledger supplies ancestors without a portrait cache.
    uint64 ProbePortraits100() const{return 0;}
    uint64 ProbeRewind100() const{
        uint64 Bytes=Rewind.GetAllocatedSize();
        for(const auto& Stamp:Rewind)Bytes+=Stamp.Data.GetAllocatedSize()+sizeof(LLHistory);
        return Bytes;
    }
'@
Edit-Once $stage '#include "UnrealClient.h"' @'
#include "UnrealClient.h"
#include "Misc/ScopeExit.h"
#include "HAL/PlatformMemory.h"
#include "LiveTrace.h"
'@
Edit-Once $stage 'Visit(ExplicitSeed?Seed:Classic?306u:709u,9600,false,!Classic,Social,Classic?0u:Working);' @'
const int32 Initial100=ExplicitSeed&&Seed==71028u&&FParse::Param(FCommandLine::Get(),TEXT("LumeLiveCheck"))?21438:9600;
        Visit(ExplicitSeed?Seed:Classic?306u:709u,Initial100,false,!Classic,Social,Classic?0u:Working);
'@
Edit-Once $stage 'const float Dt=FMath::Clamp(DeltaSeconds,.0001f,.25f);' @'
const float Dt=FMath::Clamp(DeltaSeconds,.0001f,.25f);
#include "LiveProbe.inl"
'@
Edit-Once $stage 'else if(!PrimeLeft)TestFrame(Dt);' 'else if(!PrimeLeft&&!LiveProbe100)TestFrame(Dt);'

$pf=[Environment]::GetFolderPath('ProgramFilesX86')
$vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if(!$vs){throw 'Install Desktop development with C++'}
$ver=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
$vc="$vs/VC/Tools/MSVC/$ver"
$kits="$pf/Windows Kits/10"
$sdk=Get-ChildItem "$kits/Include" -Directory | Where-Object {Test-Path "$($_.FullName)/ucrt/stdio.h"} |
    Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
if(!$sdk){throw 'Install a Windows SDK'}
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
$bin="$vc/bin/Hostx64/x64"
try {
    $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    $flags='/nologo','/TC','/std:c11','/O2','/fp:strict','/MD','/utf-8'
    $lib="$src/Source/ThirdParty/Lumen/LumenCore.lib"
    & "$bin/cl.exe" @flags /c /Zl "/I$src" "/Fo$src/LiveCore.obj" "$PSScriptRoot/LiveCore.c"
    if($LASTEXITCODE){throw 'Counter core compilation failed'}
    & "$bin/lib.exe" /NOLOGO "/OUT:$lib" "$src/LiveCore.obj"
    if($LASTEXITCODE){throw 'Counter library failed'}
    & "$bin/cl.exe" @flags "/Fo$src/LiveSmoke.obj" "/Fe$src/LiveSmoke.exe" "$PSScriptRoot/LiveSmoke.c" /link $lib
    if($LASTEXITCODE){throw 'Counter fixture compilation failed'}
    & "$bin/cl.exe" @flags "/Fo$src/LiveNative.obj" "/Fe$src/LiveNative.exe" "$PSScriptRoot/LiveNative.c"
    if($LASTEXITCODE){throw 'Unmodified reader compilation failed'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
}
foreach($rule in 3,4,100,101){
    $seen=@(& "$src/LiveSmoke.exe" $rule)
    if($LASTEXITCODE){throw "Counter failure $rule"}
    $expected=@(& "$src/LiveNative.exe" 709 $rule 0 40)
    if($LASTEXITCODE){throw "Control failure $rule"}
    if($seen.Count -ne 10 -or ($seen -join '|') -cne ($expected[0,1,6,11,16,21,26,31,36,41] -join '|')){
        throw "Counter mismatch $rule"
    }
}
Write-Host "PASS four 40-tick controls with discarded render copies in $src"
if(!$Build){return}

$vars='DOTNET_CLI_TELEMETRY_OPTOUT','DOTNET_NOLOGO','DOTNET_CLI_HOME','TEMP','TMP'
$old=@{}
foreach($key in $vars){$old[$key]=[Environment]::GetEnvironmentVariable($key,'Process')}
try {
    $env:DOTNET_CLI_TELEMETRY_OPTOUT='1'
    $env:DOTNET_NOLOGO='1'
    $env:DOTNET_CLI_HOME="$src/Intermediate/DotNet"
    $env:TEMP=(New-Item -ItemType Directory "$src/Intermediate/Temp" -Force).FullName
    $env:TMP=$env:TEMP
    & "$Engine/Engine/Build/BatchFiles/Build.bat" Lumenlife Win64 Shipping "-Project=$src/Lumenlife.uproject" "-Log=$src/Build.log" -WaitMutex -NoHotReloadFromIDE -NoUBTMakefiles "-UBARootDir=$src/Intermediate/UBA" "-UBAHost=127.0.0.1" -UBADisableRemote -MaxParallelActions=4
    if($LASTEXITCODE){throw 'Live Shipping build failed'}
} finally {
    foreach($key in $vars){[Environment]::SetEnvironmentVariable($key,$old[$key],'Process')}
}
$target="$src/Windows"
New-Item -ItemType Directory -Path "$target/Lumenlife" | Out-Null
foreach($dir in 'Binaries','Content'){
    Copy-Item -LiteralPath "$Windows/Lumenlife/$dir" -Destination "$target/Lumenlife" -Recurse
}
Copy-Item -LiteralPath "$Windows/Engine" -Destination $target -Recurse
$probe=Get-FrameBinary $target
Copy-Item -LiteralPath "$src/Binaries/Win64/Lumenlife-Win64-Shipping.exe" -Destination $probe -Force
$probeHash=(Get-FileHash -LiteralPath $probe).Hash
if($probeHash -eq $originalHash -or (Get-FileHash -LiteralPath $originalGame).Hash -ne $originalHash){
    throw 'Expected a separate Shipping probe and an unchanged original'
}
[ordered]@{
    revision=$revision;msvc=$ver;sdk=$sdk;original=$originalHash;probe=$probeHash
    reader=(Get-FileHash -LiteralPath "$src/LiveNative.exe").Hash
} | ConvertTo-Json | Set-Content -LiteralPath "$src/LiveBuild.json"
Write-Output "Prepared $probe ($probeHash)"
