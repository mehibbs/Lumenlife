# The default runs only constructed observations and archived controls.
[CmdletBinding()]
param([ValidateSet('Fixtures','Build','First','Pilot','Development','Repeat','Report','Check')][string]$Phase='Fixtures',
    [ValidateRange(1,3)][int]$Workers=1,[switch]$Verify)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$dir=(New-Item -ItemType Directory -Force -Path "$root/Saved/Crossing104F").FullName
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
Push-Location -LiteralPath $dir
try {
    if($Verify -and $Phase -ne 'Report'){throw 'Use verification with Report'}
    if($Phase -eq 'Check'){
        & node "$PSScriptRoot/Ecology.cjs"
        if($LASTEXITCODE){throw 'Historical controls failed'}
        & node "$PSScriptRoot/Archive.cjs" check
        if($LASTEXITCODE){throw 'Published crossing checks failed'}
        return
    }
    if($Phase -in 'Development','Repeat'){
        $start=if($Phase -eq 'Development'){71005}else{71025}
        $last=if($Phase -eq 'Development'){71024}else{71048}
        $digest=Get-Content Binary.txt
        if($digest -cne (Get-FileHash Survey.exe).Hash){throw 'Survey executable changed after pilot'}
        & node "$PSScriptRoot/Study.cjs" ($start-1)
        if($LASTEXITCODE){throw 'Preceding block failed'}
        $done=@($start..$last | ForEach-Object -Parallel {
            $ErrorActionPreference='Stop'
            $seed=$_
            $out=$using:dir
            Push-Location -LiteralPath $out
            try {
                foreach($rule in 100,104,103,10401){
                    $rows=@(& "$out/Survey.exe" $seed $rule)
                    if($LASTEXITCODE -or $rows.Count -ne 5){throw "Survey failed $seed $rule"}
                    [IO.File]::WriteAllLines("$out/$seed-$rule-Field.csv",[string[]]$rows,[Text.Encoding]::ASCII)
                }
                Write-Host "PASS four arms $seed"
                $seed
            } finally {Pop-Location}
        } -ThrottleLimit $Workers)
        if($done.Count -ne $last-$start+1){throw 'Incomplete block'}
        if($digest -cne (Get-FileHash Survey.exe).Hash){throw 'Changed executable during trial'}
        & node "$PSScriptRoot/Study.cjs" $last
        if($LASTEXITCODE){throw 'Block validation failed'}
        return
    }
    if($Phase -in 'First','Pilot','Report'){
        if($Phase -ne 'Report'){
            $binary=(Get-FileHash Survey.exe).Hash
            if($Phase -eq 'First'){
                Set-Content Binary.txt -Value $binary -Encoding ascii
                $seeds=@(709)
            }else{
                if((Get-Content Binary.txt) -cne $binary){throw 'Changed survey executable'}
                & node "$PSScriptRoot/Study.cjs" 709
                if($LASTEXITCODE){throw 'Incomplete regression sea'}
                $seeds=71001..71004
            }
            foreach($seed in $seeds){
                foreach($rule in 100,104,103,10401){
                    $rows=@(& ./Survey.exe $seed $rule)
                    if($LASTEXITCODE -or $rows.Count -ne 5){throw "Survey failed $seed $rule"}
                    [IO.File]::WriteAllLines("$dir/$seed-$rule-Field.csv",[string[]]$rows,[Text.Encoding]::ASCII)
                    Write-Host "PASS $seed $rule"
                }
                & node "$PSScriptRoot/Study.cjs" $seed
                if($LASTEXITCODE){throw "Study check failed at $seed"}
            }
        }else{
            & node "$PSScriptRoot/Study.cjs" 71048
            if($LASTEXITCODE){throw 'Study check failed'}
            $mode=if($Verify){'verify'}else{'report'}
            & node "$PSScriptRoot/Archive.cjs" $mode
            if($LASTEXITCODE){throw 'Compact tables failed'}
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
    if($Phase -eq 'Build'){
        foreach($source in 'Bridge','Bridge/Core','Source/ThirdParty/Lumen','Tests/Social'){
            $dest=New-Item -ItemType Directory -Force -Path "src/$source"
            Get-ChildItem -LiteralPath "$root/$source" -File | Where-Object {$_.Extension -in '.c','.inc','.h'} | Copy-Item -Destination $dest.FullName
        }
        Copy-Item -LiteralPath "$root/Tests/Lab.h" -Destination src/Tests
        Copy-Item -LiteralPath "$PSScriptRoot/Taps.h","$PSScriptRoot/Control.h" -Destination src/Bridge/Core
        $prior=Get-Content -Raw -LiteralPath "$root/Tests/WorkingShore/Field.c"
        $entry=$prior.IndexOf('int main(int argc,char **argv)')
        $header=$prior.IndexOf('puts("seed,rules,tick,hash')
        $end=$prior.IndexOf('for(int t=1;t<=DURATION;t++)')
        if($entry -lt 1 -or $header -lt $entry -or $end -lt $header){throw 'Check historical field reader'}
        $reader=$prior.Substring(0,$entry)+'static void print_fields(void){'+$prior.Substring($header,$end-$header)+'}'
        Set-Content -LiteralPath src/Tests/Social/FieldReader.h -Encoding utf8 -Value $reader
        $engine='src/Bridge/Core/engine.c'
        foreach($hook in @(
            @($engine,'#include "signals.h"',('#include "Taps.h"'+[char]10+'#include "signals.h"')),
            @($engine,'static void spawnLight(int type,float x,float y){','static void spawnLight(int type,float x,float y){taps.offers++;'),
            @($engine,'if(activeContext->shore.rules)activeContext->shore.generation[i]++;','if(activeContext->shore.rules)activeContext->shore.generation[i]++;supply_tap(i);'),
            @($engine,'static void step(void){',('#include "Control.h"'+[char]10+'static void step(void){start_taps();')),
            @($engine,'  materials_begin();','  materials_begin();capture_control();'),
            @($engine,'  float x=a->x,y=a->y,pace=',('  memcpy(taps.motor[slot(a)],a->motor,sizeof a->motor);'+[char]10+'  float x=a->x,y=a->y,pace=')),
            @('src/Bridge/Core/signals.h','  lab.light+=cost;','  lab.light+=cost;taps.signal[a-s.life]=cost;')
        )){
            $path,$key,$replacement=$hook
            $body=Get-Content -Raw -LiteralPath $path
            if([regex]::Matches($body,[regex]::Escape($key)).Count -ne 1){throw "Check observer anchor $key"}
            Set-Content -LiteralPath $path -Encoding utf8 -NoNewline -Value $body.Replace($key,$replacement)
        }
        & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /cgthreads1 /fp:strict /MD /utf-8 /WX /Isrc/Tests/Social /FoSurvey.obj /FeSurvey.exe "$PSScriptRoot/Survey.c"
        if($LASTEXITCODE){throw 'Survey compilation failed'}
        return
    }
    & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /cgthreads1 /fp:strict /W4 /WX /MD /utf-8 /FoFixture.obj /FeFixture.exe "$PSScriptRoot/Fixture.c"
    if($LASTEXITCODE){throw 'Crossing evidence compilation failed'}
    & ./Fixture.exe
    if($LASTEXITCODE){throw 'Crossing evidence fixtures failed'}
    # Exercise the separate, constructed movement courses against the same
    # engine. Keep the compiler products in this reader's scratch directory.
    & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /cgthreads1 /fp:strict /MD /utf-8 /FoCourses.obj /FeCourses.exe "$root/Tests/Crossings/Crossings.c"
    if($LASTEXITCODE){throw 'Fixed-input course compilation failed'}
    & ./Courses.exe
    if($LASTEXITCODE){throw 'Fixed-input courses failed'}
    & node "$PSScriptRoot/Ecology.cjs"
    if($LASTEXITCODE){throw 'Historical control checks failed'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
