# Compile a temporary observer build. No production files are modified.
[CmdletBinding()]
param([ValidateSet('Fixtures','Build','First','Pilot','Development','Repeat','Report','Follow','Check')][string]$Phase='Fixtures',
    [ValidateRange(1,3)][int]$Workers=1,[switch]$Verify)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$dir=(New-Item -ItemType Directory -Force -Path "$root/Saved/Shore103F").FullName
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
Push-Location -LiteralPath $dir
try {
    if($Verify -and $Phase -ne 'Report'){throw 'Use -Verify with -Phase Report'}
    if($Phase -eq 'Check'){
        & node "$PSScriptRoot/Budget.cjs"
        if($LASTEXITCODE){throw 'Historical checks failed'}
        & node "$PSScriptRoot/Report.cjs" check
        if($LASTEXITCODE){throw 'Archive checks failed'}
        return
    }
    if($Phase -in 'Development','Repeat'){
        if((Get-Content -LiteralPath Binary.txt) -cne (Get-FileHash Survey.exe).Hash){throw 'Changed program between blocks'}
        $start=if($Phase -eq 'Development'){71005}else{71025}
        $last=if($Phase -eq 'Development'){71024}else{71048}
        & node "$PSScriptRoot/Study.cjs" ($start-1)
        if($LASTEXITCODE){throw 'Prior block incomplete'}
        $done=@($start..$last | ForEach-Object -Parallel {
            $ErrorActionPreference='Stop'
            $seed=$_
            $out=$using:dir
            Push-Location -LiteralPath $out
            try {
                foreach($rule in 103,100,10301,10302){
                    $data=@(& "$out/Survey.exe" $seed $rule)
                    if($LASTEXITCODE -or $data.Count -ne 5){throw "Failed sea $seed rule $rule"}
                    [IO.File]::WriteAllLines("$out/$seed-$rule-Field.csv",[string[]]$data,[Text.Encoding]::ASCII)
                }
                Write-Host "PASS four arms $seed"
                $seed
            } finally {Pop-Location}
        } -ThrottleLimit $Workers)
        if($done.Count -ne $last-$start+1){throw 'Incomplete run'}
        & node "$PSScriptRoot/Study.cjs" $last
        if($LASTEXITCODE){throw 'Block check failed'}
        return
    }
    if($Phase -in 'First','Pilot','Report'){
        if($Phase -ne 'Report'){
            $hash=(Get-FileHash -Algorithm SHA256 -LiteralPath Survey.exe).Hash
            if($Phase -eq 'First'){Set-Content -LiteralPath Binary.txt -Value $hash -Encoding ascii}
            elseif((Get-Content -LiteralPath Binary.txt) -cne $hash){throw 'Pilot binary changed'}
            foreach($seed in 709,71001,71002,71003,71004){
                foreach($rule in 103,100,10301,10302){
                    if(($Phase -eq 'First') -ne ($seed -eq 709 -and $rule -eq 103)){continue}
                    $data=@(& ./Survey.exe $seed $rule)
                    if($LASTEXITCODE -or $data.Count -ne 5){throw "Failed sea $seed rule $rule"}
                    [IO.File]::WriteAllLines("$dir/$seed-$rule-Field.csv",[string[]]$data,[Text.Encoding]::ASCII)
                    Write-Host "PASS $seed $rule"
                }
            }
        }
        if($Phase -eq 'First'){return}
        $last=if($Phase -eq 'Pilot'){71004}else{71048}
        & node "$PSScriptRoot/Study.cjs" $last
        if($LASTEXITCODE){throw 'Allocation report failed'}
        if($Verify){
            & node "$PSScriptRoot/Report.cjs" verify
            if($LASTEXITCODE){throw 'Field reproduction failed'}
        }
        return
    }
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
    if($Phase -eq 'Follow'){
        & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /FeFollow.exe "$PSScriptRoot/Follow.c" "$root/Bridge/LumenCore.c"
        if($LASTEXITCODE){throw 'Follow-up compilation failed'}
        & node "$PSScriptRoot/Follow.cjs"
        if($LASTEXITCODE){throw 'Follow-up failed'}
        return
    }
    foreach($source in 'Bridge','Bridge/Core','Source/ThirdParty/Lumen','Tests/Social'){
        $dest=New-Item -ItemType Directory -Force -Path "src/$source"
        Get-ChildItem -LiteralPath "$root/$source" -File | Where-Object {$_.Extension -in '.c','.inc','.h'} | Copy-Item -Destination $dest.FullName
    }
    Copy-Item -LiteralPath "$root/Tests/Lab.h" -Destination src/Tests
    Copy-Item -LiteralPath "$PSScriptRoot/Capture.h" -Destination src/Bridge/Core
    # Import only the historical counters. Keep its original test entry
    # point and the shared sources untouched in the checkout.
    $prior=Get-Content -Raw -LiteralPath "$root/Tests/WorkingShore/Field.c"
    $entry=$prior.IndexOf('int main(int argc,char **argv)')
    if($entry -lt 1){throw 'Check historical field reader'}
    Set-Content -LiteralPath src/Tests/Social/FieldReader.h -Encoding utf8 -Value $prior.Substring(0,$entry)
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
    if($Phase -eq 'Build'){
        & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /Isrc/Bridge /Isrc/Tests/Social /FoSurvey.obj /FeSurvey.exe "$PSScriptRoot/Survey.c"
        if($LASTEXITCODE){throw 'Flow evidence compilation failed'}
        return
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
