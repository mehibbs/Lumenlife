# Build the C library and portable clock fixture only. UBT is a separate phase.
function New-ReturnProbe([string]$Out, [string]$Revision) {
    $scratch = "$Out/Probe"
    New-Item -ItemType Directory -Path $scratch | Out-Null
    # Keep the original native code and module sources. The archive does
    # not need uncooked sound sources as Shipping uses the existing cook.
    git -C $root --no-replace-objects archive --format=tar "--output=$Out/Source.tar" $Revision -- Source Config Lumenlife.uproject Bridge/Core Bridge/LumenCore.c 'Bridge/*.inc'
    if ($LASTEXITCODE) { throw 'Failed to export the reviewed revision' }
    tar.exe -xf "$Out/Source.tar" -C $scratch
    if ($LASTEXITCODE) { throw 'Failed to unpack the scratch source' }
    foreach ($path in $runtime.blobs.Keys) {
        $blob = git -C $root hash-object --no-filters -- "$scratch/$path"
        if ($LASTEXITCODE -or $blob -cne $runtime.blobs[$path]) { throw "Exported blob mismatch at $path" }
    }
    $module = "$scratch/Source/Lumenlife"
    Copy-Item -LiteralPath "$PSScriptRoot/LiveProbe.inl","$root/Tests/Performance100/LiveTrace.h" -Destination $module
    if ($runtime.version -eq 129) {
        Edit-Once "$module/LiveProbe.inl" 'LUMEN_RETURN_128' $runtime.receipt
    }
    Edit-Once "$scratch/Bridge/Core/engine.c" 's.tick++;night=darkness();zone_step();' @'
s.tick++;
  if (activeContext == live100_world)
    ++live100_totals.ticks;
  night=darkness();
  zone_step();
'@
    Edit-Once "$scratch/Bridge/Core/engine.c" 'decide(a);' @'
decide(a);
    if (activeContext == live100_world)
      live100_choice(&live100_totals, s.tick, a->id, (uint)a->neural[0]);
'@
    Edit-Once "$module/LumeClock.h" 'int32 Present() const{return ll_tick(Active.GetData());}' @'
int32 Present() const{return ll_tick(Active.GetData());}
    const void* DeliverySource() const { return Source().GetData(); }
'@
    Edit-Once "$module/Landfall.cpp" '#include "UnrealClient.h"' @'
#include "UnrealClient.h"
#include "Misc/ScopeExit.h"
#include "HAL/PlatformMemory.h"
#include "LiveTrace.h"
'@
    Edit-Once "$module/Landfall.cpp" 'else if(!PrimeLeft)TestFrame(Dt);' 'else if(!PrimeLeft&&!DeliveryProbe)TestFrame(Dt);'
    Edit-Once "$module/Landfall.cpp" 'const float Dt=FMath::Clamp(DeltaSeconds,.0001f,.25f);' @'
const float Dt=FMath::Clamp(DeltaSeconds,.0001f,.25f);
    constexpr int32 ReturnFirst = 9600;
    const double ReturnSeconds = FParse::Param(FCommandLine::Get(), TEXT("LumeLongReturn")) ? 300. : 30.;
#include "LiveProbe.inl"
'@
    Edit-Once "$module/LiveTrace.h" 'ticks,decisions,sequence;' 'ticks,decisions,sequence,events,eventOrder;'
    Copy-Item -LiteralPath "$root/Tests/Performance100/LiveCore.c" -Destination $scratch
    Edit-Once "$scratch/LiveCore.c" '{0,0,2166136261u}' '{0,0,2166136261u,0,2166136261u}'
    # Observe the completed assignment before the ring advances. The pointer
    # excludes look-ahead, rewind, study and other disposable contexts.
    Edit-Once "$scratch/Bridge/Core/wild.h" 't->head=(t->head+1)%LL_BEATS;' @'
  if (activeContext == live100_world) {
    const unsigned char *bytes = (const unsigned char *)&t->beats[t->head];
    for (unsigned int index = 0; index < sizeof(LLBeat); ++index)
      live100_totals.eventOrder = (live100_totals.eventOrder ^ bytes[index]) * 16777619u;
    ++live100_totals.events;
  }
  t->head=(t->head+1)%LL_BEATS;
'@
    $stage = Get-Content -LiteralPath "$module/Landfall.cpp" -Raw
    foreach ($anchor in 'else if(!PrimeLeft&&!DeliveryProbe)TestFrame(Dt);',
        'SeaStep=FastClock.Step(FrameStart,Dt,ContinuousFast);', 'Advance(SeaStep);',
        'Simulation.Seek(Simulation.Cursor()+DeltaSeconds*Rate*16.);', 'if(AutoElapsed>=120.f)') {
        if ([regex]::Matches($stage,[regex]::Escape($anchor)).Count -ne 1) { throw "Unexpected hook $anchor" }
    }

    $pf = [Environment]::GetFolderPath('ProgramFilesX86')
    $vs = & "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (!$vs) { throw 'Install MSVC Desktop C++ tools' }
    $version = (Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
    $vc = "$vs/VC/Tools/MSVC/$version"
    $kits = "$pf/Windows Kits/10"
    $sdk = Get-ChildItem "$kits/Include" -Directory | Where-Object { Test-Path "$($_.FullName)/ucrt/stdio.h" } |
        Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1 -ExpandProperty Name
    if (!$sdk) { throw 'Install a Windows SDK' }
    $savedInclude = $env:INCLUDE
    $savedLib = $env:LIB
    $native = "$scratch/Source/ThirdParty/Lumen"
    $library = "$native/LumenCore.lib"
    Push-Location -LiteralPath $Out
    try {
        $env:INCLUDE = "$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
        $env:LIB = "$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
        $bin = "$vc/bin/Hostx64/x64"
        $flags = '/nologo','/O2','/fp:strict','/cgthreads1','/MD','/utf-8','/WX'
        & "$bin/cl.exe" @flags /TC /std:c11 /c /Zl "/I$module" /FoProbeCore.obj "$scratch/LiveCore.c"
        if ($LASTEXITCODE) { throw 'Instrumented core failed to compile' }
        & "$bin/lib.exe" /NOLOGO "/OUT:$library" ProbeCore.obj
        if ($LASTEXITCODE) { throw 'Library build failed' }
        & "$bin/cl.exe" @flags /TC /std:c11 /FeReturnReader.exe "$PSScriptRoot/Reader.c"
        if ($LASTEXITCODE) { throw 'Native reader failed to compile' }
        foreach ($name in 'CoreMinimal','Containers/ChunkedArray','Misc/Base64','Misc/CommandLine',
            'Misc/Parse','Misc/Crc','Misc/FileHelper','Misc/Paths','HAL/FileManager') {
            New-Item -ItemType File -Force -Path "include/$name.h" | Out-Null
        }
        & "$bin/cl.exe" @flags /std:c++17 /EHsc /W4 /Iinclude "/I$native" "/I$module" /FeReturnFixture.exe "$PSScriptRoot/Fixture.cpp" $library Crypt32.lib
        if ($LASTEXITCODE) { throw 'Portable stage fixture failed to compile' }
        [ordered]@{msvc=$version; sdk=$sdk; flags=$flags} | ConvertTo-Json | Set-Content -LiteralPath Toolchain.json
    } finally {
        Pop-Location
        $env:INCLUDE = $savedInclude
        $env:LIB = $savedLib
    }
    foreach ($rule in 2,3,4,100,101,110,112) {
        $case = New-Item -ItemType Directory -Path "$Out/Fixture/$rule"
        Push-Location -LiteralPath $case.FullName
        try {
            & "$Out/ReturnFixture.exe" $rule
            if ($LASTEXITCODE) { throw "Probe fixture failed on rule $rule" }
            & "$Out/ReturnReader.exe" 71038 $rule 980 1020 > Native.csv
            if ($LASTEXITCODE) { throw "Independent reader failed on rule $rule" }
        } finally {
            Pop-Location
        }
    }
    $stall = New-Item -ItemType Directory -Path "$Out/Fixture/Stall"
    Push-Location -LiteralPath $stall.FullName
    try {
        & "$Out/ReturnFixture.exe" 112 Stall
        if ($LASTEXITCODE) { throw 'Recovery or proof save fixture failed' }
        & "$Out/ReturnReader.exe" 71038 112 980 1045 > Native.csv
        if ($LASTEXITCODE) { throw 'Recovery replay failed' }
    } finally {
        Pop-Location
    }
}
