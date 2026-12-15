[CmdletBinding()]
param([string]$ViewRoot,[switch]$Generate)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
if(!$ViewRoot){$ViewRoot=$root}
$view=Join-Path (Resolve-Path -LiteralPath $ViewRoot).Path 'Source/Lumenlife'
$out=(New-Item -ItemType Directory -Path "$root/Saved/MealRecord/$([guid]::NewGuid().ToString('N'))").FullName
$pf=[Environment]::GetFolderPath('ProgramFilesX86')
$vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if(!$vs){throw 'Install MSVC Desktop C++ tools'}
$ver=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
$vc="$vs/VC/Tools/MSVC/$ver"
$kits="$pf/Windows Kits/10"
$sdk=Get-ChildItem "$kits/Include" -Directory | Where-Object {Test-Path "$($_.FullName)/ucrt/stdio.h"} |
    Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
if(!$sdk){throw 'Install a Windows SDK'}

function Set-RecordSites([string]$Source,[string]$Destination,$Sites){
    $code=Get-Content -Raw -LiteralPath $Source
    foreach($anchor in $Sites.Keys){
        if([regex]::Matches($code,[regex]::Escape($anchor)).Count -ne 1){throw "Review observer at $anchor"}
        $code=$code.Replace($anchor,$Sites[$anchor])
    }
    Set-Content -LiteralPath $Destination -Value $code -NoNewline -Encoding utf8
}

$oldInc=$env:INCLUDE
$oldLib=$env:LIB
Push-Location -LiteralPath $out
try {
    $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    $cc="$vc/bin/Hostx64/x64/cl.exe"
    $flags='/nologo','/O2','/cgthreads1','/fp:strict','/MD','/utf-8','/WX'
    Write-Output "MSVC $ver, Windows SDK $sdk, scratch $out"
    & $cc @flags /TC /std:c11 /LD /FeReference.dll "$root/Tests/FoodCatalogue/Reference.c"
    if($LASTEXITCODE){throw 'Reference compilation failed'}

    # Reuse the fixed-input meal pilot, including its plain DLL, accounting
    # and native solitary copies. Only the scratch build sees the observers.
    New-Item -ItemType Directory -Path Core | Out-Null
    Copy-Item -LiteralPath "$root/Bridge/LumenCore.c" -Destination .
    $engine="$root/Bridge/Core/engine.c"
    $code=Get-Content -Raw -LiteralPath $engine
    $start=$code.IndexOf('habitat_used(p->x,p->y,1);')
    $end=$code.IndexOf('}else if(p->type==2 &&')
    $gain='float value=gain(a,nutrition,1,0);'
    if($start -lt 0 -or $end -le $start){throw 'Review native solitary boundaries'}
    $bite=$code.Substring($start,$end-$start)
    if(!$bite.Contains($gain) -or !$bite.Contains('shoreRecord->meal[')){throw 'Missing native solitary credit'}
    $bite=$bite.Replace($gain,'float value=gain(a,price(base,nutrition,partA,units,strength,&offered),1,0);')
    Set-Content -LiteralPath Bite.inc -Value $bite -Encoding utf8
    Set-RecordSites $engine 'Core/engine.c' ([ordered]@{
        'int i=pick(FOOD);'='attempt(type);int i=pick(FOOD);'
        'if(activeContext->shore.rules)activeContext->shore.generation[i]++;'='if(activeContext->shore.rules)activeContext->shore.generation[i]++;arrive(i);'
        'tide_birth(a,p);'='tide_birth(a,p);admit(slot(a),p?slot(p):-1);note_admission(slot(a));'
        'tide_remove(i,s.n-1);'='tide_remove(i,s.n-1);remove_actor(i,s.n-1);'
        'a->energy-=cost;a->reward-=cost;'='charge(slot(a),cost);a->energy-=cost;a->reward-=cost;'
        'lab_gain(a,amount,kind);'='if(!copying)lab_gain(a,amount,kind);'
        'habitat_used(p->x,p->y,1);'='before_meal(slot(a),i);habitat_used(p->x,p->y,1);'
        $gain='float value=gain(a,marker(nutrition),1,0);note_single(slot(a),i,value);paid(slot(a),i,nutrition,value);'
        'p->type=0;record(PAIR'='depart(i,0);p->type=0;record(PAIR'
        'if(s.tick-p->birth>HZ*(p->type==2?112:86))p->type=0;'='if(s.tick-p->birth>HZ*(p->type==2?112:86)){if(p->type)depart(i,1);p->type=0;}'
        'float otherValue=gain(near,right,2,a->id);'='float otherValue=gain(near,right,2,a->id);note_pair(i,a->id,near->id,value,otherValue);'
        'tide_beat(LL_SCAVENGE,a,r->id,r->x,r->y,amount);'='note_remains(a->id,r->id,amount);tide_beat(LL_SCAVENGE,a,r->id,r->x,r->y,amount);'
        'tide_attack(a,b,credited);'='note_drain(a->id,b->id,q,credited);tide_attack(a,b,credited);'
        'lab.given+=q;'='note_gift(a->id,b->id,q);lab.given+=q;'
        'if(shoreRecord)shoreRecord->mouth['='note_mouth(slot(a),radius+7);if(shoreRecord)shoreRecord->mouth['
    })
    Set-RecordSites "$root/Bridge/Core/brain.h" 'Core/brain.h' @{
        '#ifdef LL_TEST_FOOD_CUE'='#define LL_TEST_FOOD_CUE(actor,index,remains,cue,vision,distance,demo) note_decision(slot(actor),vision,index,remains!=NULL)
#ifdef LL_TEST_FOOD_CUE'
    }
    Set-RecordSites "$root/Tests/LightMeals/Pilot.c" 'Observed.c' @{
        'for(int tick=1;tick<=9600;tick++){'='note_tick();for(int tick=1;tick<=9600;tick++){'
        'if(tick==1920||tick==9600)checkpoint();'='note_tick();if(tick==1920||tick==9600)checkpoint();'
    }
    & $cc @flags /TC /std:c11 /I. "/I$root/Bridge" "/I$root/Bridge/Core" "/I$root/Tests/LightMeals" /FeRecord.exe "$PSScriptRoot/Record.c" /link Reference.lib
    if($LASTEXITCODE){throw 'Recorder compilation failed'}
    & ./Record.exe
    if($LASTEXITCODE){throw 'Meal recording failed'}
    & node "$root/Tests/LightMeals/Check.cjs"
    if($LASTEXITCODE){throw 'Fixed-input reference mismatch'}
    & node "$PSScriptRoot/Clip.cjs"
    if($LASTEXITCODE){throw 'Meal clip reconstruction failed'}
    if($Generate){
        Write-Output 'Candidate files are in scratch. Archive and panel checks require a normal run.'
        return
    }
    $files='Bites.csv','Pushes.csv','Pins.csv','Local.csv','Exposure.csv','Payments.csv','Summary.csv','MealRecord.inl'
    foreach($file in $files){
        $reference=if($file -eq 'MealRecord.inl'){"$root/Source/Lumenlife/$file"}else{"$root/Notes/Data/11.2/Record/$file"}
        $actual=(Get-Content -Raw -LiteralPath $file).Replace("`r`n","`n")
        $expected=(Get-Content -Raw -LiteralPath $reference).Replace("`r`n","`n")
        if($actual -cne $expected){throw "Meal record mismatch in $file"}
    }
    Write-Output 'PASS generated MealRecord.inl and seven evidence tables'
    if((Test-Path -LiteralPath "$view/MealView.cpp") -or $PSBoundParameters.ContainsKey('ViewRoot')){
        & $cc @flags /std:c++17 /EHsc /W4 "/I$view" "/I$root/Source/Lumenlife" "/I$root/Source/ThirdParty/Lumen" /FeClip.exe "$PSScriptRoot/Clip.cpp" "$view/MealView.cpp"
        if($LASTEXITCODE){throw 'Meal clip C++ compilation failed'}
        & ./Clip.exe
        if($LASTEXITCODE){throw 'Meal clip integration failed'}
    }else{
        Write-Output 'MealView is absent in this checkout. Use -ViewRoot for its C++ panel checks.'
    }
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
