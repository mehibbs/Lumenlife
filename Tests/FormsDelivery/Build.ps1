# The only source edits during a build are to a fresh git archive. The
# original game, existing probe sources, staging directory and saves stay put.
function New-DeliverySource([string]$Candidate,[string]$Head,[string]$Scratch){
    New-Item -ItemType Directory -Path $Scratch | Out-Null
    $folder = if (git -C $Candidate ls-tree --name-only $Head -- LumenCore) { "LumenCore" } else { "Bridge" }
    if ($LASTEXITCODE) { throw "Cannot identify core folder at $Head" }
    git -C $Candidate archive --format=zip -o "$Scratch/Source.zip" $Head -- Source $folder Config Lumenlife.uproject
    if($LASTEXITCODE){throw 'Cannot export the reviewed candidate source'}
    Expand-Archive -LiteralPath "$Scratch/Source.zip" -DestinationPath $Scratch
    $module="$Scratch/Source/Lumenlife"
    $stage="$module/Landfall.cpp"
    Copy-Item -LiteralPath "$PSScriptRoot/LiveProbe.inl","$PSScriptRoot/../Performance100/LiveTrace.h" -Destination $module
    $core="$Scratch/$folder/Core/engine.c"
    $tick='if(activeContext==live100_world)live100_totals.ticks++;'
    $decision='if(activeContext==live100_world)live100_choice(&live100_totals,s.tick,a->id,(uint)a->neural[0]);'
    if((Get-Content -Raw -LiteralPath $core).Contains('/* TEST:')){
        Edit-Once $core '/* TEST:tick-advanced */' $tick
        Edit-Once $core '/* TEST:decision-made */' $decision
    }else{
        # Historical candidates predate the named sites.
        Edit-Once $core 's.tick++;night=darkness();zone_step();' "s.tick++;$tick night=darkness();zone_step();"
        Edit-Once $core 'decide(a);' "decide(a);$decision"
    }
    Edit-Once "$module/LumeClock.h" 'int32 Present() const{return ll_tick(Active.GetData());}' @'
int32 Present() const{return ll_tick(Active.GetData());}
    const void* DeliverySource() const{return Source().GetData();}
'@
    Edit-Once $stage '#include "UnrealClient.h"' @'
#include "UnrealClient.h"
#include "Misc/ScopeExit.h"
#include "HAL/PlatformMemory.h"
#include "LiveTrace.h"
'@
    Edit-Once $stage 'const float Dt=FMath::Clamp(DeltaSeconds,.0001f,.25f);' @'
const float Dt=FMath::Clamp(DeltaSeconds,.0001f,.25f);
#include "LiveProbe.inl"
'@
    Edit-Once $stage 'else if(!PrimeLeft)TestFrame(Dt);' 'else if(!PrimeLeft&&!DeliveryProbe)TestFrame(Dt);'
}

function Build-DeliveryCounters([string]$Candidate,[string]$Scratch){
    $pf=[Environment]::GetFolderPath('ProgramFilesX86')
    $vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if(!$vs){throw 'Install the MSVC Desktop C++ tools'}
    $version=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
    $vc="$vs/VC/Tools/MSVC/$version"
    $kits="$pf/Windows Kits/10"
    $sdk=Get-ChildItem "$kits/Include" -Directory | Where-Object {Test-Path "$($_.FullName)/ucrt/stdio.h"} |
        Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
    if(!$sdk){throw 'Install a Windows SDK'}
    $oldInc=$env:INCLUDE
    $oldLib=$env:LIB
    $bin="$vc/bin/Hostx64/x64"
    $lib="$Scratch/Source/ThirdParty/Lumen/LumenCore.lib"
    $prior="$PSScriptRoot/../Performance100"
    try {
        $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
        $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
        $flags='/nologo','/TC','/std:c11','/O2','/fp:strict','/MD','/utf-8'
        & "$bin/cl.exe" @flags /c /Zl "/I$Scratch" "/Fo$Scratch/LiveCore.obj" "$prior/LiveCore.c"
        if($LASTEXITCODE){throw 'Counter core compilation failed'}
        & "$bin/lib.exe" /NOLOGO "/OUT:$lib" "$Scratch/LiveCore.obj"
        if($LASTEXITCODE){throw 'Counter library failed'}
        # Both independent source readers resolve their headers in the selected
        # candidate. LiveNative uses the original, uninstrumented engine.
        & "$bin/cl.exe" @flags "/Fo$Scratch/Smoke.obj" "/Fe$Scratch/Smoke.exe" "$Candidate/Tests/Performance100/LiveSmoke.c" /link $lib
        if($LASTEXITCODE){throw 'Counter smoke compilation failed'}
        & "$bin/cl.exe" @flags "/Fo$Scratch/Plain.obj" "/Fe$Scratch/Plain.exe" "$Candidate/Tests/Performance100/LiveNative.c"
        if($LASTEXITCODE){throw 'Counter reference compilation failed'}
    } finally {
        $env:INCLUDE=$oldInc
        $env:LIB=$oldLib
    }
    foreach($rule in 100,110){
        $seen=@(& "$Scratch/Smoke.exe" $rule)
        if($LASTEXITCODE){throw "Probe smoke failure $rule"}
        $plain=@(& "$Scratch/Plain.exe" 709 $rule 0 40)
        if($LASTEXITCODE -or $seen.Count -ne 10 -or $plain.Count -ne 42 -or
           ($seen -join '|') -cne ($plain[0,1,6,11,16,21,26,31,36,41] -join '|')){
            throw "Tick, RNG or decision mismatch in the 40-tick control for $rule"
        }
    }
    [ordered]@{msvc=$version;sdk=$sdk;counterLibrary=(Get-FileHash -LiteralPath $lib).Hash} |
        ConvertTo-Json | Set-Content -LiteralPath "$Scratch/Toolchain.json"
    Write-Host 'PASS counters on rules 100 and 110, 40 ticks including discarded render copies'
}

function Build-DeliveryShipping([string]$Engine,[string]$Scratch,[string]$Windows){
    $old=@{}
    foreach($key in 'DOTNET_CLI_TELEMETRY_OPTOUT','DOTNET_NOLOGO','DOTNET_CLI_HOME','TEMP','TMP'){
        $old[$key]=[Environment]::GetEnvironmentVariable($key,'Process')
    }
    try {
        $env:DOTNET_CLI_TELEMETRY_OPTOUT='1'
        $env:DOTNET_NOLOGO='1'
        $env:DOTNET_CLI_HOME="$Scratch/Intermediate/DotNet"
        $env:TEMP=(New-Item -ItemType Directory "$Scratch/Intermediate/Temp" -Force).FullName
        $env:TMP=$env:TEMP
        & "$Engine/Engine/Build/BatchFiles/Build.bat" Lumenlife Win64 Shipping "-Project=$Scratch/Lumenlife.uproject" "-Log=$Scratch/Build.log" -WaitMutex -NoHotReloadFromIDE -NoUBTMakefiles "-UBARootDir=$Scratch/Intermediate/UBA" "-UBAHost=127.0.0.1" -UBADisableRemote -MaxParallelActions=1
        if($LASTEXITCODE){throw 'Diagnostic Shipping build failed'}
    } finally {
        foreach($key in $old.Keys){[Environment]::SetEnvironmentVariable($key,$old[$key],'Process')}
    }
    $target="$Scratch/Windows"
    New-Item -ItemType Directory -Path "$target/Lumenlife" | Out-Null
    Copy-Item -LiteralPath "$Windows/Lumenlife/Binaries","$Windows/Lumenlife/Content" -Destination "$target/Lumenlife" -Recurse
    Copy-Item -LiteralPath "$Windows/Engine" -Destination $target -Recurse
    $probe=Get-FrameBinary $target
    Copy-Item -LiteralPath "$Scratch/Binaries/Win64/Lumenlife-Win64-Shipping.exe" -Destination $probe -Force
}
