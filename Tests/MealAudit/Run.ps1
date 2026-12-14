[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$pf=[Environment]::GetFolderPath('ProgramFilesX86')
$vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if(!$vs){throw 'Install MSVC Desktop C++'}
$version=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
$vc="$vs/VC/Tools/MSVC/$version"
$kits="$pf/Windows Kits/10"
$sdk=Get-ChildItem "$kits/Include" -Directory | Where-Object {Test-Path "$($_.FullName)/ucrt/stdio.h"} |
    Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
if(!$sdk){throw 'Install Windows SDK'}
$run=New-Item -ItemType Directory -Path "$root/Saved/MealAudit/Run-$([guid]::NewGuid().ToString('N').Substring(0,10))"
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
Push-Location -LiteralPath $run.FullName
try {
    $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    Write-Output "MSVC $version, Windows SDK $sdk, $($run.FullName)"
    $cl="$vc/bin/Hostx64/x64/cl.exe"
    $common='/nologo','/O2','/cgthreads1','/fp:strict','/MD','/utf-8','/WX','/TC','/std:c11'
    & $cl @common /LD /FeReference.dll "$PSScriptRoot/Reference.c"
    if($LASTEXITCODE){throw 'Native replay compilation failed'}
    New-Item -ItemType Directory Core | Out-Null
    Copy-Item -LiteralPath "$root/Bridge/LumenCore.c" -Destination .
    $code=Get-Content -Raw -LiteralPath "$root/Bridge/Core/engine.c"
    $points=[ordered]@{
        'static void spawnLight(int type,float x,float y){'='$& audit_attempt(type);'
        'static float gain(Mote *a,float amount,int kind,int partnerId){'='static float gain(Mote *,float,int,int);
static float recorded_gain(Mote *a,float amount,int kind,int partnerId){'
        '  senseGrid();'='  audit_supply();$&'
        '  a->energy-=cost;a->reward-=cost;'='  audit_cost(slot(a),cost);$&'
        'int offset=s.n?pick(s.n):0;'='$& audit_start(offset);'
        'b->energy-=q;b->reward-=q;'='audit_exchange(slot(a),slot(b),q,0);$&'
        'a->energy-=q;a->reward-=q;'='audit_exchange(slot(a),slot(b),q,1);$&'
        '  if(shoreRecord)shoreRecord->mouth['='  audit_mouth(slot(a),cell);$&'
        'habitat_used(p->x,p->y,1);'='audit_light(i,slot(a),-1);$&'
        'habitat_used(p->x,p->y,2);'='audit_light(i,slot(a),slot(near));$&'
        'if(s.materials.count)materials_end();'='audit_finish();$&'
    }
    foreach($point in $points.Keys){
        if(([regex]::Matches($code,[regex]::Escape($point))).Count -ne 1){throw "Review observation point $point"}
        $code=$code.Replace($point,$points[$point].Replace('$&',$point))
    }
    Set-Content -LiteralPath Core/engine.c -Value $code -Encoding utf8
    & $cl @common /I. "/I$root/Bridge" "/I$root/Bridge/Core" /FeAudit.exe "$PSScriptRoot/Audit.c" /link Reference.lib
    if($LASTEXITCODE){throw 'Meal observer compilation failed'}
    & ./Audit.exe | Tee-Object -FilePath Native.log
    if($LASTEXITCODE){throw 'Meal observer mismatch'}
    $reference=Import-Csv "$root/Notes/Data/11.0/Field/Growth/Audit.csv" | Where-Object {
        $_.rules -eq '110' -and $_.seed -in '71001','71013','71038' -and $_.tick -in '1920','9600'
    }
    $steps=Import-Csv Stops.csv | Where-Object { $_.tick -in '1920','9600' }
    $columns='seed','rules','tick','hash','tideHash','socialHash','ruleHash','bodyHash','lightHash','rng',
        'epoch','population','births','deaths','serial','movement','signalCost'
    if($steps.Count -ne 6 -or $reference.Count -ne 6 -or (Compare-Object $reference $steps -Property $columns)){
        throw 'Archived rule 110 checkpoint mismatch'
    }
    $recorded=(Get-Content "$root/Notes/Data/11.2/Audit/Stops.csv") -join "`n"
    if($recorded -cne ((Get-Content Stops.csv) -join "`n")){throw 'Dated replay hashes changed'}
    Write-Output 'PASS six growth audit checkpoints and all dated native hashes'
    & node "$PSScriptRoot/Check.cjs" $run.FullName | Tee-Object -FilePath Check.log
    if($LASTEXITCODE){throw 'Independent meal reconstruction failed'}
    foreach($name in 'Contacts','Diet','Totals','Profiles','Digests'){
        $expected=(Get-Content -LiteralPath "$root/Notes/Data/11.2/Audit/$name.csv") -join "`n"
        if($expected -cne ((Get-Content -LiteralPath "$name.csv") -join "`n")){
            throw "Meal audit archive mismatch in $name"
        }
    }
    Write-Output 'PASS recorded observations and all trace digests'
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
