# Reproduce the 5.0 paired-world experiment without touching the UE build.
[CmdletBinding()]
param([string]$StudyDir,[switch]$CheckOnly,[switch]$ReportOnly)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
if(!$StudyDir){$StudyDir=Join-Path $root 'Saved\Study5'}
$archive=Join-Path $root 'Notes\Data\Study5.csv'
if($ReportOnly){
    $csv=$archive
}else{
    $finder=Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio\Installer\vswhere.exe'
    $vs=& $finder -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if(!$vs){throw 'Install the MSVC desktop C++ tools'}
    $ver=(Get-Content (Join-Path $vs 'VC\Auxiliary\Build\Microsoft.VCToolsVersion.default.txt') -Raw).Trim()
    $vc=Join-Path $vs "VC\Tools\MSVC\$ver"
    $bin=Join-Path $vc 'bin\Hostx64\x64'
    $kits=Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Windows Kits\10'
    $sdk=Get-ChildItem "$kits\Include" -Directory|Where-Object {Test-Path "$($_.FullName)\ucrt\stdio.h"} |Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1 -ExpandProperty Name
    if(!$sdk){throw 'A Windows SDK is required'}
    $oldInc=$env:INCLUDE
    $oldLib=$env:LIB
    $dir=(New-Item -ItemType Directory -Force -Path $StudyDir).FullName
    $csv=Join-Path $dir 'Study5.csv'
    if($csv -eq $archive){throw 'Use a scratch directory to preserve the reference CSV'}
    $program=Join-Path $dir 'Study.exe'
    $object=Join-Path $dir 'Study.obj'
    try{
        $env:INCLUDE="$vc\include;$kits\Include\$sdk\ucrt;$kits\Include\$sdk\shared;$kits\Include\$sdk\um"
        $env:LIB="$vc\lib\x64;$kits\Lib\$sdk\ucrt\x64;$kits\Lib\$sdk\um\x64"
        Write-Output "MSVC $ver, SDK $sdk"
        & "$bin\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 "/Fe$program" "/Fo$object" "$root\Tests\Study.c"
        if($LASTEXITCODE){throw 'Study compilation failed'}
        & $program
        if($LASTEXITCODE){throw 'Encounter check failed'}
        if($CheckOnly){return}
        Write-Output 'Replaying the demonstration and 48 other worlds under seven conditions'
        $demo=@(& $program 306 1)
        if($LASTEXITCODE -or $demo.Count -ne 8){throw 'Demo regression'}
        $worlds=@(& $program 3001 48)
        if($LASTEXITCODE -or $worlds.Count -ne 337){throw 'Cohort regression'}
        $all=$demo+$worlds[1..336]
        Set-Content -LiteralPath $csv -Value $all -Encoding ascii
        Write-Output $csv
        if(Test-Path -LiteralPath $archive){
            if(($all -join "|") -ceq ((Get-Content -LiteralPath $archive) -join "|")){
                Write-Output 'All 343 rows match the archived baseline'
            }else{Write-Warning 'Run differs from archived 5.0 observations'}
        }
    }finally{
        $env:INCLUDE=$oldInc
        $env:LIB=$oldLib
    }
}
# Report one equally weighted observation per seed, excluding the showcase.
$rows=@(Import-Csv -LiteralPath $csv | Where-Object {$_.seed -ne '306'})
$metrics='useful','uses','shared','saved','population','site','savingRate','sharingRate'
$arms='normal','frozen','no_retention','no_imitation','td_only','no_grip','wild_only'
$byArm=@{}
if($rows.Count -ne 336){throw 'Missing cohort rows'}
foreach($arm in $arms){
    $samples=@($rows | Where-Object {$_.arm -eq $arm} | Sort-Object seed)
    if($samples.Count -ne 48){throw "Missing rows for $arm"}
    for($i=0;$i -lt 48;$i++){
        $r=$samples[$i]
        if([int]$r.seed -ne 3001+$i -or [int]$r.end_tick -ne 11520){throw 'Mismatched seed or tick'}
        if($arm -ne 'normal' -and $r.fork_hash -ne $byArm.normal[$i].fork_hash){throw "Mismatched forks for seed $($r.seed)"}
        $r | Add-Member -NotePropertyName site -NotePropertyValue ([int]([int]$r.first_site_tick -gt 0))
        $r | Add-Member -NotePropertyName savingRate -NotePropertyValue (16000*[double]$r.saved/[double]$r.exposure_body_ticks)
        $r | Add-Member -NotePropertyName sharingRate -NotePropertyValue (16000*[double]$r.shared/[double]$r.exposure_body_ticks)
    }
    $byArm[$arm]=$samples
}
Write-Output 'Means over 48 worlds. Site is a fraction. Rates are per 1,000 creature-seconds with reeds.'
Write-Output ("arm  "+($metrics -join '  '))
foreach($arm in $arms){
    $means=foreach($m in $metrics){
        $values=foreach($r in $byArm[$arm]){[double]$r.$m}
        '{0:F4}' -f ($values | Measure-Object -Average).Average
    }
    Write-Output ($arm+'  '+($means -join '  '))
}
# Reuse identical indices across every arm and measure. Each index selects
# one whole seed pair. A tick, visit or birth is never a sampling unit.
function Get-StudyInterval([double[]]$Values){
    $generator=[Random]::new(5001)
    $means=[double[]]::new(10000)
    for($r=0;$r -lt $means.Length;$r++){
        $total=0.0
        for($i=0;$i -lt 48;$i++){$total+=$Values[$generator.Next(48)]}
        $means[$r]=$total/48
    }
    [Array]::Sort($means)
    return $means[249],$means[9749]
}
Write-Output 'Paired mean differences with 95% bootstrap and t intervals, then seed wins / losses'
foreach($pair in 'normal frozen','normal no_retention','normal no_imitation','td_only frozen'){
    $a,$b=$pair.Split(' ')
    Write-Output "$a minus $b"
    foreach($m in $metrics){
        $delta=for($i=0;$i -lt 48;$i++){[double]$byArm[$a][$i].$m - [double]$byArm[$b][$i].$m}
        $mean=($delta | Measure-Object -Average).Average
        $ss=0.0
        foreach($d in $delta){$ss+=($d-$mean)*($d-$mean)}
        $half=2.011741*[Math]::Sqrt($ss/(47*48))
        $lo,$hi=Get-StudyInterval $delta
        $wins=@($delta|Where-Object {$_ -gt 0}).Count
        $losses=@($delta|Where-Object {$_ -lt 0}).Count
        Write-Output ('  {0,-12} {1,9:F4}  [{2:F4}, {3:F4}]  [{4:F4}, {5:F4}]  {6} / {7}' -f $m,$mean,$lo,$hi,($mean-$half),($mean+$half),$wins,$losses)
    }
}
