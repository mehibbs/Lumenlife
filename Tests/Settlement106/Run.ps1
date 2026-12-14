[CmdletBinding()]
param(
    [ValidateSet('Smoke','Cases','Check')][string]$Phase='Smoke',
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag='Settlement106J',
    [switch]$Verify
)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
if($Phase -eq 'Check'){
    & node "$PSScriptRoot/Report.cjs" check
    if($LASTEXITCODE){throw 'Archived settlement comparison failed'}
    return
}
$out=(New-Item -ItemType Directory -Force -Path "$root/Saved/$Tag/$Phase").FullName
$pf=[Environment]::GetFolderPath('ProgramFilesX86')
$vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if(!$vs){throw 'Install MSVC Desktop C++ tools'}
$ver=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
$vc="$vs/VC/Tools/MSVC/$ver"
$kits="$pf/Windows Kits/10"
$sdk=Get-ChildItem "$kits/Include" -Directory | Where-Object {Test-Path "$($_.FullName)/ucrt/stdio.h"} |
    Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
if(!$sdk){throw 'Install a Windows SDK'}
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
Push-Location -LiteralPath $out
try {
    $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    & node "$PSScriptRoot/Select.cjs" $Phase.ToLowerInvariant() Selection.txt
    if($LASTEXITCODE){throw 'Selection check failed'}
    # Add taps only in the private build, retaining the 9.6 suppression and
    # successful light allocation points.
    foreach($source in 'Bridge','Bridge/Core','Source/ThirdParty/Lumen'){
        $dest=New-Item -ItemType Directory -Force -Path "src/$source"
        Get-ChildItem -LiteralPath "$root/$source" -File | Where-Object {$_.Extension -in '.c','.inc','.h'} |
            Copy-Item -Destination $dest.FullName
    }
    $engine='src/Bridge/Core/engine.c'
    $material='src/Bridge/Core/materials.h'
    foreach($hook in @(
        @($engine,'static void spawnLight(int type,float x,float y){','static void arrival(Light *p);static void spawnLight(int type,float x,float y){'),
        @($engine,'s.lights[i]=(Light){x,y,type,s.tick};','s.lights[i]=(Light){x,y,type,s.tick};arrival(s.lights+i);'),
        @($material,'static float materials_cost(Mote *a,float cost){','static int exclude(Mote*,LLFrond*,float*);static void measure_cost(Mote*,float,float,float);static float materials_cost(Mote *a,float cost){float workedHigh=0;'),
        @($material,'if((m->controls&MAT_WILD_COVER)&&p->revision)continue;','if(exclude(a,p,&workedHigh)||((m->controls&MAT_WILD_COVER)&&p->revision))continue;'),
        @($material,'return cost*(1-high)+effort;','measure_cost(a,cost,high,workedHigh);return cost*(1-high)+effort;')
    )){
        $file,$key,$replacement=$hook
        $text=Get-Content -LiteralPath $file -Raw
        if([regex]::Matches($text,[regex]::Escape($key)).Count -ne 1){throw "Check the hook for $key"}
        Set-Content -LiteralPath $file -Encoding utf8 -Value ($text.Replace($key,$replacement))
    }
    & "$vc/bin/Hostx64/x64/cl.exe" /nologo /O2 /cgthreads1 /fp:strict /MD /utf-8 /WX /TC /std:c11 /Isrc/Bridge /FoDisrupt.obj /FeDisrupt.exe "$PSScriptRoot/Disrupt.c"
    if($LASTEXITCODE){throw 'Disruption comparison compilation failed'}
    & ./Disrupt.exe
    if($LASTEXITCODE){throw 'Disruption comparison failed'}
    & node "$PSScriptRoot/Report.cjs" $Phase.ToLowerInvariant() $(if($Verify){'verify'}else{'report'})
    if($LASTEXITCODE){throw 'Report check failed'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
