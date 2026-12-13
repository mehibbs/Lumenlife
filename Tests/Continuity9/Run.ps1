# Serial development survey, run in PowerShell 7 from this checkout.
[CmdletBinding()]
param(
    [ValidateSet('All','Example','Census','Follow','Supply','Report','Timeline')][string]$Phase='All',
    [switch]$Smoke,[switch]$Check,
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag='Study'
)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$seeds=if($Smoke){71003,71009,71012,71013,71028}else{71001..71048}
if($Smoke){$Tag+='-Smoke'}
$dir=(New-Item -ItemType Directory -Force -Path "$root/Saved/Continuity9/$Tag").FullName
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
Push-Location -LiteralPath $dir
try {
    if($Phase -ne 'Report'){
        $pf=[Environment]::GetFolderPath('ProgramFilesX86')
        $vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if(!$vs){throw 'Install MSVC Desktop C++'}
        $ver=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
        $vc="$vs/VC/Tools/MSVC/$ver"
        $kits="$pf/Windows Kits/10"
        $sdk=Get-ChildItem "$kits/Include" -Directory | Where-Object {Test-Path "$($_.FullName)/ucrt/stdio.h"} | Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
        if(!$sdk){throw 'Install Windows SDK'}
        $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
        $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
        Write-Host "MSVC $ver, Windows SDK $sdk"
        if($Phase -eq 'Timeline'){
            & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /c /FoBridge.obj "$root/Bridge/LumenCore.c"
            if($LASTEXITCODE){throw 'Observer bridge compilation failed'}
            & "$vc/bin/Hostx64/x64/cl.exe" /nologo /std:c++17 /EHsc /O2 /fp:strict /MD /utf-8 /W4 /WX "/I$root/Source/ThirdParty/Lumen" /FoTimeline.obj /FeTimeline.exe "$PSScriptRoot/Timeline.cpp" Bridge.obj
            if($LASTEXITCODE){throw 'Timeline compilation failed'}
            & ./Timeline.exe
            if($LASTEXITCODE){throw 'Timeline validation failed'}
            if($Check){
                & "$vc/bin/Hostx64/x64/cl.exe" /nologo /std:c++17 /EHsc /O2 /fp:strict /MD /utf-8 /W4 /WX "/I$root/Source/ThirdParty/Lumen" /FoAttribution.obj /FeAttribution.exe "$PSScriptRoot/Attribution.cpp" Bridge.obj
                if($LASTEXITCODE){throw 'Attribution compilation failed'}
                $records=@('seed,social,hash,tideHash,socialHash,placements,deaths,repairs,attributed')
                $reference=Import-Csv "$root/Notes/Data/9.6/Continuity/Seas.csv" | Where-Object arm -eq 'usual'
                foreach($seed in $seeds){
                    foreach($rule in 0,1){
                        if(!(Test-Path "joins-$seed-$rule-usual.csv")){throw 'Run the census in this directory first'}
                        $line=& ./Attribution.exe $seed $rule
                        if($LASTEXITCODE){throw "Repair attribution failed for $seed $rule"}
                        $actual=@($records[0],$line) | ConvertFrom-Csv
                        $known=$reference | Where-Object {$_.seed -eq $seed -and $_.social -eq $rule}
                        foreach($field in 'seed','social','hash','tideHash','socialHash','placements','deaths','repairs'){
                            if($actual.$field -ne $known.$field){throw "Attribution mismatch for $seed $rule $field"}
                        }
                        $records+=$line
                    }
                    Write-Host "Checked attribution $seed"
                }
                Set-Content -LiteralPath Attribution.csv -Encoding ascii -NoNewline -Value (($records -join "`n")+"`n")
                $archived=Get-Content -LiteralPath "$root/Notes/Data/9.6/Continuity/Attribution.csv" |
                    Where-Object {$_ -like 'seed,*' -or [int]($_.Split(',')[0]) -in $seeds}
                if(($records -join "`n") -cne ($archived -join "`n")){throw 'Observer attribution changed'}
                $records | ConvertFrom-Csv | Group-Object social | ForEach-Object {
                    $totals=$_.Group | Measure-Object repairs,attributed -Sum
                    Write-Host "Rule $($_.Name) credited $($totals[1].Sum) of $($totals[0].Sum) repairs"
                }
            }
            return
        }
        if($Phase -in 'All','Example'){
            & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 "/I$root/Bridge" /FoExample.obj /FeExample.exe "$PSScriptRoot/Example.c"
            if($LASTEXITCODE){throw 'Example compilation failed'}
            & ./Example.exe
            if($LASTEXITCODE){throw 'Native regression or handoff failed'}
            if($Phase -eq 'Example'){return}
        }
        foreach($source in 'Bridge','Bridge/Core','Source/ThirdParty/Lumen'){
            $dest=New-Item -ItemType Directory -Force -Path "src/$source"
            Get-ChildItem -LiteralPath "$root/$source" -File | Where-Object {$_.Extension -in '.c','.inc','.h'} | Copy-Item -Destination $dest.FullName
        }
        $material='src/Bridge/Core/materials.h'
        $body=(Get-Content -LiteralPath $material -Raw).Replace("`r`n","`n")
        $prototypes=@'
static void paid_tick(Mote *a,int i,float saved);
static void carry_cost(Mote *a,float amount);
static void on_link(int i,int j,Mote *a,int repair);
'@
        foreach($hook in @(
            @('#define LL_MATERIALS_H',("#define LL_MATERIALS_H"+[char]10+$prototypes)),
            @('v->tick=s.tick;v->energy+=saving;', 'paid_tick(a,i,saving);v->tick=s.tick;v->energy+=saving;'),
            @('if(m->controls&MAT_NO_COVER)', 'carry_cost(a,effort);if(m->controls&MAT_NO_COVER)'),
            @('p->wear*=.79f;q->wear*=.79f;', 'on_link(index,j,a,1);p->wear*=.79f;q->wear*=.79f;'),
            @("        }`n    }`n}`nstatic void mat_release(", "        }else on_link(index,j,a,0);`n    }`n}`nstatic void mat_release(")
        )){
            $key,$replacement=$hook
            if([regex]::Matches($body,[regex]::Escape($key)).Count -ne 1){throw "Check hook $key"}
            $body=$body.Replace($key,$replacement)
        }
        Set-Content -Encoding utf8 -LiteralPath $material -Value $body
    }
    if($Phase -in 'All','Census'){
        & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /Isrc/Bridge /FoSurvey.obj /FeSurvey.exe "$PSScriptRoot/Survey.c"
        if($LASTEXITCODE){throw 'Census compilation failed'}
        foreach($seed in $seeds){
            foreach($social in 0,1){
                foreach($arm in 'usual','frozen','noGrip'){
                    & ./Survey.exe $seed $social $arm
                    if($LASTEXITCODE){throw "Failed census $seed $social $arm"}
                }
            }
            Write-Host "Counted $seed"
        }
    }
    if($Phase -ne 'Census'){
        if($Phase -ne 'Report'){
            & node "$PSScriptRoot/Analyse.cjs" --select $seeds
            if($LASTEXITCODE){throw 'Selection failed'}
        }
        if($Phase -in 'All','Follow'){
            $extra=@'
static int omit_grab(Mote *a,int i);
static void cost_at(Mote *a,int i,float cost,float high);
static void weather(int i,float wet,int joints);
static void supplied(float x,float y,int type);
'@
            foreach($hook in @(
                @($material,'#define LL_MATERIALS_H',("#define LL_MATERIALS_H"+[char]10+$extra)),
                @($material,("if(i>=0){`n            LLFrond *p=m->pieces+i;"), 'if(i>=0&&!omit_grab(a,i)){ LLFrond *p=m->pieces+i;'),
                @($material,'return cost*(1-high)+effort;', 'cost_at(a,best,cost,high);return cost*(1-high)+effort;'),
                @($material,'p->wear=mat_unit(p->wear+(.00049f+', 'weather(i,p->wet,n);p->wear=mat_unit(p->wear+(.00049f+'),
                @('src/Bridge/Core/engine.c','static void spawnLight(int type,float x,float y){','static void supplied(float x,float y,int type);static void spawnLight(int type,float x,float y){'),
                @('src/Bridge/Core/engine.c','s.lights[i]=(Light){x,y,type,s.tick};','s.lights[i]=(Light){x,y,type,s.tick};supplied(x,y,type);')
            )){
                $file,$key,$replacement=$hook
                $body=Get-Content -LiteralPath $file -Raw
                if([regex]::Matches($body,[regex]::Escape($key)).Count -ne 1){throw "Check hook $key"}
                Set-Content -Encoding utf8 -LiteralPath $file -Value ($body.Replace($key,$replacement))
            }
            & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /Isrc/Bridge /FoFollow.obj /FeFollow.exe "$PSScriptRoot/Follow.c"
            if($LASTEXITCODE){throw 'Follow-up compilation failed'}
            foreach($seed in $seeds){
                foreach($social in 0,1){
                    & ./Follow.exe $seed $social
                    if($LASTEXITCODE){throw "Failed follow-up $seed $social"}
                }
                Write-Host "Followed $seed"
            }
        }
        if($Phase -in 'All','Supply'){
            # Start again from clean source for the equal-input experiments.
            foreach($file in 'engine.c','materials.h'){
                Copy-Item -LiteralPath "$root/Bridge/Core/$file" -Destination 'src/Bridge/Core'
            }
            foreach($hook in @(
                @($material,'#define LL_MATERIALS_H',("#define LL_MATERIALS_H"+[char]10+'static int suppress(Mote *a,LLFrond *p);')),
                @($material,'if((m->controls&MAT_WILD_COVER)&&p->revision)continue;', 'if(suppress(a,p)||((m->controls&MAT_WILD_COVER)&&p->revision))continue;'),
                @('src/Bridge/Core/engine.c','static void spawnLight(int type,float x,float y){','static void supply(Light *l);static void spawnLight(int type,float x,float y){'),
                @('src/Bridge/Core/engine.c','s.lights[i]=(Light){x,y,type,s.tick};','s.lights[i]=(Light){x,y,type,s.tick};supply(s.lights+i);')
            )){
                $file,$key,$replacement=$hook
                $body=Get-Content -LiteralPath $file -Raw
                if([regex]::Matches($body,[regex]::Escape($key)).Count -ne 1){throw "Check hook $key"}
                Set-Content -Encoding utf8 -LiteralPath $file -Value ($body.Replace($key,$replacement))
            }
            & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /Isrc/Bridge /FoSupply.obj /FeSupply.exe "$PSScriptRoot/Supply.c"
            if($LASTEXITCODE){throw 'Supply compilation failed'}
            foreach($seed in $seeds){
                foreach($social in 0,1){
                    & ./Supply.exe $seed $social
                    if($LASTEXITCODE){throw "Failed supply test $seed $social"}
                }
                Write-Host "Compared $seed"
            }
        }
        if($Phase -in 'All','Supply','Report'){
            & node "$PSScriptRoot/Analyse.cjs" --report $seeds
            if($LASTEXITCODE){throw 'Analysis failed'}
            if($Check){
                & node "$PSScriptRoot/Checks.cjs" $seeds
                if($LASTEXITCODE){throw 'Archived results differ'}
            }
        }
    }
} finally {
    Pop-Location
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
}
