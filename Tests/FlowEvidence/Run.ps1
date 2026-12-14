# Compile a temporary observer build. No production files are modified.
[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$dir=(New-Item -ItemType Directory -Force -Path "$root/Saved/Shore103F").FullName
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
Push-Location -LiteralPath $dir
try {
    $pf=[Environment]::GetFolderPath('ProgramFilesX86')
    $vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if(!$vs){throw 'Install MSVC Desktop C++'}
    $ver=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
    $vc="$vs/VC/Tools/MSVC/$ver"
    $kits="$pf/Windows Kits/10"
    $sdk=Get-ChildItem "$kits/Include" -Directory | Where-Object {Test-Path "$($_.FullName)/ucrt/stdio.h"} |
        Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
    if(!$sdk){throw 'Install Windows SDK'}
    $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    foreach($source in 'Bridge','Bridge/Core','Source/ThirdParty/Lumen','Tests/Social'){
        $dest=New-Item -ItemType Directory -Force -Path "src/$source"
        Get-ChildItem -LiteralPath "$root/$source" -File | Where-Object {$_.Extension -in '.c','.inc','.h'} | Copy-Item -Destination $dest.FullName
    }
    Copy-Item -LiteralPath "$root/Tests/Lab.h" -Destination src/Tests
    Copy-Item -LiteralPath "$PSScriptRoot/Capture.h" -Destination src/Bridge/Core
    $engine='src/Bridge/Core/engine.c'
    $habitat='src/Bridge/Core/habitat.h'
    foreach($hook in @(
        @($engine,'#include "habitat.h"',('#include "Capture.h"'+[char]10+'#include "habitat.h"')),
        @($engine,'static void spawnLight(int type,float x,float y){','static void spawnLight(int type,float x,float y){audit.offered++;'),
        @($engine,'if(activeContext->shore.rules)activeContext->shore.generation[i]++;','if(activeContext->shore.rules)activeContext->shore.generation[i]++;supply_added(i);'),
        @($engine,'if(flow_rule(activeContext->shore.rules))drift_lights();','before_flow();if(flow_rule(activeContext->shore.rules))drift_lights();'),
        @($habitat,'habitat_sample(x,y,type==2?.28f:.12f);','float initial[HAB_COUNT];memcpy(initial,s.fertility,sizeof initial);habitat_sample(x,y,type==2?.28f:.12f);feeding_cost(x,y,type,initial);')
    )){
        $path,$key,$replacement=$hook
        $body=Get-Content -Raw -LiteralPath $path
        if([regex]::Matches($body,[regex]::Escape($key)).Count -ne 1){throw "Check observer anchor $key"}
        Set-Content -LiteralPath $path -Encoding utf8 -NoNewline -Value $body.Replace($key,$replacement)
    }
    & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /Isrc/Bridge /Isrc/Tests /FoFixture.obj /FeFixture.exe "$PSScriptRoot/Fixture.c"
    if($LASTEXITCODE){throw 'Flow audit compilation failed'}
    & ./Fixture.exe
    if($LASTEXITCODE){throw 'Flow audit failed'}
    & node "$PSScriptRoot/Score.cjs"
    if($LASTEXITCODE){throw 'Paired outcome fixtures failed'}
    & node "$PSScriptRoot/Budget.cjs"
    if($LASTEXITCODE){throw 'Allocation and ecology fixtures failed'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
