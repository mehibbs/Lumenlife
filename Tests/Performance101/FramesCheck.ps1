# Offline only. Reuse archived intervals as inputs, with a synthetic
# rule 101 identity. Never write fixture output into a measured session.
param([Parameter(Mandatory)][string]$Scratch)
$ErrorActionPreference='Stop'
. "$PSScriptRoot/Frames.ps1"
function Confirm-BodyRejection([string]$Reason,[scriptblock]$Action){
    $failure=$null
    try {& $Action | Out-Null} catch {$failure=$_.Exception.Message}
    if(!$failure -or !$failure.Contains($Reason)){throw "Expected $Reason, got $failure"}
}
$data="$PSScriptRoot/../../Notes/Data/10.0/Performance"
$original=@(Get-BodyPlan $false)
$plan=@(Get-BodyPlan $true)
if($original.Count -ne 12 -or $plan.Count -ne 24 -or 'Load' -in $original.mode){throw 'Schedule size'}
foreach($cell in ($plan | Group-Object cell)){
    $r=$cell.Group
    if($r.Count -ne 4 -or $r[0].arm -eq $r[2].arm -or $r[1].arm -eq $r[3].arm){throw 'Order did not reverse'}
    foreach($run in $r){
        if(($run.mode -eq 'Working') -ne $run.options.Contains('-LumeWorkingShore') -or
           ($run.mode -eq 'Load') -ne $run.options.Contains('-LumeLoad') -or
           ($run.mode -eq 'Social') -ne $run.options.Contains('-LumeSocial')){throw 'Mode flags'}
        if(($run.build -eq 'Reference') -ne (!$run.arm -and $run.comparison -ne 'Load')){throw 'Wrong binary'}
    }
}
$base=Import-Csv "$data/Endpoints.csv"
$null=Get-BodyEndpoints $base $false
$test=foreach($item in ($base | Where-Object mode -EQ Working)){
    $copy=$item.PSObject.Copy()
    $copy.mode='Load';$copy.rules='3039877024';$copy.body='17'
    $copy
}
$map=Get-BodyEndpoints ($base+$test) $true
Confirm-BodyRejection 'Missing body endpoints' {Get-BodyEndpoints $base $true}
$bad=$base.Clone()
$bad[8]=$base[8].PSObject.Copy();$bad[8].rng='0'
Confirm-BodyRejection '10.0 drift' {Get-BodyEndpoints $bad $false}
$rows=Import-Csv "$data/Frames.csv"
$ms=Import-Csv "$data/Frames-ms.csv"
$digests=@{Reference='a'*64;Candidate='b'*64}
$out=(New-Item -ItemType Directory -Path "$Scratch/Synthetic").FullName
foreach($run in $plan){
    $mode=if($run.mode -eq 'Load'){'Working'}else{$run.mode}
    $source=@($rows | Where-Object {
        $_.accepted -eq '1' -and $_.build -eq 'Candidate' -and $_.comparison -eq $mode -and $_.mode -eq $mode -and
        $_.speed -eq $run.speed -and $_.round -eq $run.round -and $_.seed -eq $run.seed
    })
    if($source.Count -ne 1){throw 'Missing archived series'}
    $r=$source[0]
    $numbers=foreach($name in 'fps','p50','p95','p99'){([double]$r.$name).ToString('F2',[cultureinfo]::InvariantCulture)}
    $text="LUMEN_TIMING $($numbers[0]) fps avg, p50 $($numbers[1]) p95 $($numbers[2]) p99 $($numbers[3]) ms, >33ms $($r.above33_333) of 720"+
        " | live $($r.speed)x | population $($r.min)..$($r.max) | tick $($r.tick) | state $($r.world)"+
        " | quality $($r.scale)% tier $($r.tier) | tide $($r.tide) profile auto"
    if($run.mode -eq 'Social'){$text+=" | memory $($r.memory)"}
    if($run.mode -eq 'Working'){$text+=" | shore 100 rules $($r.rules) body $($r.body) lights $($r.lights)"}
    if($run.mode -eq 'Load'){$text+=" | shore 101 rules 3039877024 body 17 lights $($r.lights)"}
    $tries=if($run.cell -eq 1 -and $run.round -eq 1){2}else{1}
    foreach($attempt in 1..$tries){
        $dir="$out/$($run.round)-$($run.cell)-$attempt-$($run.order)"
        New-Item -ItemType Directory -Path "$dir/Saved" | Out-Null
        [pscustomobject]@{
            build=$run.build;sha256=$digests[$run.build];options=$run.options;polls=$r.polls
            overlap=[int]($tries -gt $attempt -and $run.order -eq 2);peakWS=$r.peakWS;maxPrivate=$r.maxPrivate
        } | Export-Csv -LiteralPath "$dir/Load.csv" -UseQuotes Never
        $text | Set-Content -LiteralPath "$dir/Saved/Performance.txt"
        $series=foreach($i in 0..719){"$i,$($ms[$i].($r.run))"}
        [IO.File]::WriteAllLines("$dir/Saved/Performance.csv",[string[]](@('frame,ms')+$series))
    }
}
$summary=@(Invoke-BodyFrames $plan $out @{} $digests $map -ReportOnly)
$captures=Import-Csv "$out/Frames.csv"
if($summary.Count -ne 6 -or $captures.Count -ne 26 -or ($captures[0..3].accepted -join '') -ne '0011'){
    throw 'Contaminated pair was not repeated in full'
}
$probe=$plan | Where-Object mode -EQ Load | Select-Object -First 1
$path="$out/$($probe.round)-$($probe.cell)-1-$($probe.order)"
$file="$path/Saved/Performance.txt"
$text=Get-Content -LiteralPath $file -Raw
foreach($test in @(@('shore 101','shore 100'),@('body 17','body 18'),@('profile auto','profile other'))){
    $text.Replace($test[0],$test[1]) | Set-Content -LiteralPath $file
    Confirm-BodyRejection 'Wrong load endpoint' {Read-LoadCapture $probe $path $digests.Candidate $map}
}
$text | Set-Content -LiteralPath $file
Write-Output 'PASS offline 12/24-launch plans, all 24 released endpoints, signed pairs, overlap, RNG drift and wrong-rule rejection'
