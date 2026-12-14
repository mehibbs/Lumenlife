# Synthetic reports and intervals only, under a private fixture directory.
$ErrorActionPreference='Stop'
. "$PSScriptRoot/Gate.ps1"
function Assert-GateReject([string]$Reason,[scriptblock]$Action){
    $failure=$null
    try {& $Action | Out-Null} catch {$failure=$_.Exception.Message}
    if(!$failure -or !$failure.Contains($Reason)){throw "Expected $Reason, got $failure"}
}
$plan=@(Get-GatePlan $false)
$quick=@(Get-GatePlan $true)
if($plan.Count -ne 32 -or $quick.Count -ne 16 -or ($quick[0..7].rule -join '/') -ne '3/3/4/4/100/100/101/101'){
    throw 'Wrong schedules'
}
foreach($cell in ($plan | Group-Object cell)){
    $p=$cell.Group
    if($p.Count -ne 4 -or ($p.arm -join '') -notin '0110','1001' -or
       ($p.options | Sort-Object -Unique).Count -ne 1){throw 'Not a reversed same-rule pair'}
    foreach($r in $p){
        if(($r.arm -eq 1) -ne ($r.build -eq 'Candidate') -or
           ($r.rule -eq 4) -ne $r.options.Contains('-LumeSocial') -or
           ($r.rule -eq 100) -ne $r.options.Contains('-LumeWorkingShore') -or
           ($r.rule -eq 101) -ne $r.options.Contains('-LumeLoad')){throw 'Incorrect rule or build'}
    }
}
$map=Get-GateEndpoints
$seal=@{hashes=@{Reference='a'*64;Candidate='b'*64}}
$out=(New-Item -ItemType Directory -Path "$PSScriptRoot/../../Saved/Shore102B/Fixture-$([guid]::NewGuid().ToString('N'))").FullName
function Write-GateFixture($Run,[int]$Attempt,[double]$Ms,[int]$Overlap){
    $dir="$out/$($Run.round)-$($Run.cell)-$Attempt-$($Run.order)"
    New-Item -ItemType Directory -Path "$dir/Saved" -Force | Out-Null
    [pscustomobject]@{build=$Run.build;options=$Run.options;sha256=$seal.hashes[$Run.build]
        polls=5;overlap=$Overlap;peakWS=1;maxPrivate=1} | Export-Csv "$dir/Load.csv" -UseQuotes Never
    $ref=$map["$($Run.seed)/$($Run.mode)/$($Run.speed)"]
    $v=$Ms.ToString('F2',[cultureinfo]::InvariantCulture)
    $fps=(720000/(719*$Ms+40)).ToString('F2',[cultureinfo]::InvariantCulture)
    $text="LUMEN_TIMING $fps fps avg, p50 $v p95 $v p99 $v ms, >33ms 1 of 720 | live $($Run.speed)x"+
        " | population $($ref.min)..$($ref.max) | tick $($ref.tick) | state $($ref.world) | quality 100% tier 0 | tide $($ref.tide) profile auto"
    if($Run.rule -eq 4){$text+=" | memory $($ref.memory)"}
    if([int]$Run.rule -ge 100){$text+=" | shore $($Run.rule) rules $($ref.rules) body $($ref.body) lights $($ref.lights)"}
    $text | Set-Content "$dir/Saved/Performance.txt"
    $rows=foreach($i in 0..718){"$i,$($v)00"}
    [IO.File]::WriteAllLines("$dir/Saved/Performance.csv",[string[]](@('frame,ms')+$rows+'719,40.0000'))
}
foreach($run in $plan){
    if($run.round -eq 1 -and $run.cell -eq 1){
        Write-GateFixture $run 1 12 $run.arm
        Write-GateFixture $run 2 (10+$run.arm) 0
    }else{Write-GateFixture $run 1 (10+$run.arm) 0}
}
$results=@(Invoke-GatePairs $plan $out $seal)
$rows=Import-Csv "$out/Frames.csv"
if($results.Count -ne 8 -or $rows.Count -ne 34 -or ($rows[0..3].accepted -join '') -ne '0011' -or
   @($results | Where-Object pairedP95ChangePct -NE 10).Count){throw 'Failed retry or 10% boundary'}
foreach($r in (Import-Csv "$out/Hashes.csv")){
    if((Get-FileHash "$out/$($r.file)").Hash -ne $r.sha256){throw 'Wrong report hash'}
}
$run=$plan[15];$dir="$out/1-8-1-2";$sha=$seal.hashes.Reference
$file="$dir/Saved/Performance.txt"
$original=Get-Content $file -Raw
foreach($fault in 'shore 101','population 58','body 3362734711','state 2359451456'){
    $original.Replace($fault,$fault+'1') | Set-Content $file
    Assert-GateReject 'Rule 101 endpoint' {Read-GateSample $run $dir $sha $map}
}
$original.Replace('p95 10.00','p95 10.01') | Set-Content $file
Assert-GateReject 'Wrong percentile' {Read-GateSample $run $dir $sha $map}
$original | Set-Content $file
Assert-GateReject 'Wrong load log' {Read-GateSample $run $dir $seal.hashes.Candidate $map}
Write-GateFixture $plan[14] 1 11.01 0
Assert-GateReject 'p95 exceeded' {Invoke-GatePairs $plan $out $seal}
Write-GateFixture $plan[14] 1 11 0
Write-Output 'PASS synthetic 32/16 schedules, matched rule flags, opposite orders, endpoint rejection, overlap retry, CSV hashes, 10% passes and 10.05% fails'
