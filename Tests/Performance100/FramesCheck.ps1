# Offline fixtures only. Use all 64 archived 9.7 runs to exercise the
# parser. Synthetic hashes stand in for a third mode and a second binary.
# No game, compiler, reader, timer or process monitor is started here.
[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
. "$PSScriptRoot/FramesData.ps1"
. "$PSScriptRoot/FramesSession.ps1"
function Confirm-FrameRejection([string]$Message,[scriptblock]$Test){
    $failure=$null
    try { & $Test | Out-Null } catch { $failure=$_.Exception.Message }
    if(!$failure -or !$failure.Contains($Message)){throw "Expected '$Message', got '$failure'"}
}
$runner="$PSScriptRoot/Frames.ps1"
$all=@(& $runner -PlanOnly)
$smoke=@(& $runner -PlanOnly -Smoke)
$filtered=@(& $runner -PlanOnly -Smoke -Rounds 2 -Comparison Working -Scenes Busy -Speeds 1)
if($all.Count -ne 192 -or $smoke.Count -ne 18 -or $filtered.Count -ne 4 -or
   ($filtered.arm -join '') -ne '1001' -or ($smoke.cell | Measure-Object -Maximum).Maximum -ne 9){
    throw 'Unexpected schedule'
}
Confirm-FrameRejection 'No matching' {& $runner -PlanOnly -Smoke -Speeds 10}
foreach($pair in ($all | Group-Object round,cell)){
    $a,$b=$pair.Group | Sort-Object arm
    if($pair.Count -ne 2 -or $a.order -eq $b.order -or $a.mode -ne $(if($b.mode -eq 'Social'){'Social'}else{'Ordinary'}) -or
       $b.build -ne 'Candidate' -or $b.mode -ne $b.comparison -or
       ($a.build -eq 'Candidate') -ne ($a.comparison -eq 'Working') -or
       ($a.order -eq 1) -ne (($a.scene -eq 'Quiet') -eq ($a.round%2 -eq 1))){throw 'Pair order or build'}
    foreach($side in $pair.Group){
        $pace=if($side.speed -eq '0.25'){'-LumeQuarter'}else{"-LumePace$($side.speed)"}
        if(!$side.options.EndsWith($pace) -or
           $side.options.Contains('-LumeWorkingShore') -ne ($side.mode -eq 'Working') -or
           $side.options.Contains('-LumeSocial') -ne ($side.mode -eq 'Social')){throw 'Launch flags'}
    }
}

$root=(Resolve-Path "$PSScriptRoot/../..").Path
$archive=Import-Csv "$root/Notes/Data/9.7/Modes.csv"
$ms=Import-Csv "$root/Notes/Data/9.7/Modes-ms.csv"
$native=foreach($r in ($archive | Where-Object round -EQ 1)){
    $mode=if([int]$r.social){'Social'}else{'Ordinary'}
    $row=[pscustomobject]@{seed=$r.seed;mode=$mode;speed=$r.speed;tick=$r.tick;min=$r.min;max=$r.max
        rng='123';world=$r.world;tide=$r.tide;memory=$r.memory;rules='0';body='0';lights='0'}
    $row
    if($mode -eq 'Ordinary'){
        $copy=$row.PSObject.Copy()
        $copy.mode='Working';$copy.world=([long]$r.world-1).ToString()
        $copy.rules='1';$copy.body='2';$copy.lights='3'
        $copy
    }
}
$ref=Get-FrameEndpoints $native
Confirm-FrameRejection 'Need 24' {Get-FrameEndpoints $native[0..22]}
$bad=$native.Clone();$bad[0]=$native[0].PSObject.Copy();$bad[0].world='1'
Confirm-FrameRejection 'Legacy world' {Get-FrameEndpoints $bad}

$out=(New-Item -ItemType Directory -Path "$root/Saved/Shore100B/Frames-fixture-$([guid]::NewGuid().ToString('N'))").FullName
$plan=@(& $runner -PlanOnly -Rounds 2)
$digests=@{Reference=$reference96;Candidate=('a'*64)}
$used=@{}
foreach($run in $plan){
    $sourceRound=2*($run.round-1)+$run.arm+1
    $social=[int]($run.mode -eq 'Social')
    $original=@($archive | Where-Object {
        $_.seed -eq $run.seed -and $_.speed -eq $run.speed -and $_.social -eq $social -and $_.round -eq $sourceRound
    })
    if($original.Count -ne 1){throw 'Missing archive row'}
    $r=$original[0]
    $sourceKey="$($r.round)-$($r.cell)-1-$($r.order)"
    $used[$sourceKey]=1
    $endpoint=$ref["$($run.seed)/$($run.mode)/$($run.speed)"]
    $summary="LUMEN_TIMING $($r.fps) fps avg, p50 $($r.p50) p95 $($r.p95) p99 $($r.p99) ms, >33ms $($r.above33_333) of 720"+
        " | live $($r.speed)x | population $($r.min)..$($r.max) | tick $($r.tick) | state $($endpoint.world)"+
        " | quality $($r.scale)% tier $($r.tier) | tide $($r.tide) profile auto"
    if($social){$summary+=" | memory $($r.memory)"}
    if($run.mode -eq 'Working'){$summary+=' | shore 100 rules 1 body 2 lights 3'}
    if($run.round -eq 2 -and $run.build -eq 'Candidate'){$summary+=' | rng 123'}
    $attempts=if($run.round -eq 1 -and $run.cell -eq 1){2}else{1}
    foreach($try in 1..$attempts){
        $dir="$out/$($run.round)-$($run.cell)-$try-$($run.order)"
        New-Item -ItemType Directory -Path "$dir/Saved" | Out-Null
        [pscustomobject]@{
            build=$run.build;sha256=$digests[$run.build];options=$run.options;polls=$r.polls
            overlap=[int]($try -lt $attempts -and $run.order -eq 2);peakWS=$r.peakWS;maxPrivate=$r.maxPrivate
        } | Export-Csv -LiteralPath "$dir/Load.csv" -UseQuotes Never
        $summary | Set-Content -LiteralPath "$dir/Saved/Performance.txt"
        $frames=foreach($i in 0..719){"$i,$($ms[$i].$sourceKey)"}
        [IO.File]::WriteAllLines("$dir/Saved/Performance.csv",[string[]](@('frame,ms')+$frames))
    }
}
if($used.Count -ne 64){throw 'Incomplete archived interval coverage'}
$report=@(Invoke-FrameMatrix $plan $out @{} $digests $ref -ReportOnly)
$rows=Import-Csv "$out/Frames.csv"
$pairs=Import-Csv "$out/Pairs.csv"
$raw=Import-Csv "$out/Frames-ms.csv"
if($rows.Count -ne 98 -or $report.Count -ne 24 -or $pairs.Count -ne 48 -or
   ($rows[0..3].accepted -join '') -ne '0011' -or $raw.Count -ne 720 -or
   $raw[0].PSObject.Properties.Name.Count -ne 98 -or $raw[0].'1-1-1-1' -ne $ms[0].'1-1-1-1'){
    throw 'Retry or output layout'
}
if([math]::Abs([double]$pairs[0].p95ChangePct-100*([double]$rows[3].p95/[double]$rows[2].p95-1)) -gt 1e-7){
    throw 'Wrong p95 direction'
}
# A one-round filtered smoke proof has just two records. Check both its
# normal output and a run in which all three attempts have a competing job.
$one=@(& $runner -PlanOnly -Smoke -Rounds 1 -Comparison Working -Scenes Busy -Speeds 1)
$subset=(New-Item -ItemType Directory -Path "$out/Single").FullName
foreach($order in 1,2){
    Copy-Item -LiteralPath "$out/1-9-1-$order" -Destination "$subset/1-9-1-$order" -Recurse
}
$single=@(Invoke-FrameMatrix $one $subset @{} $digests $ref -ReportOnly)
if($single.Count -ne 1 -or $single[0].rounds -ne 1){throw 'Single pair summary'}
$reject=(New-Item -ItemType Directory -Path "$out/Reject").FullName
foreach($attempt in 1..3){
    foreach($order in 1,2){
        $dir="$reject/1-9-$attempt-$order"
        Copy-Item -LiteralPath "$out/1-9-1-$order" -Destination $dir -Recurse
        $load=Import-Csv "$dir/Load.csv"
        $load.overlap=1
        $load | Export-Csv -LiteralPath "$dir/Load.csv" -UseQuotes Never
    }
}
Confirm-FrameRejection 'Three contaminated attempts' {Invoke-FrameMatrix $one $reject @{} $digests $ref -ReportOnly}
if(Test-Path "$reject/Summary.csv"){throw 'Accepted contaminated sample'}
$run=$plan[5];$dir="$out/1-3-1-2";$sha=$digests[$run.build]
$file="$dir/Saved/Performance.txt"
$text=Get-Content -LiteralPath $file -Raw
foreach($fault in @(
    @(' \| shore .*','','Missing Working Shore hashes'),
    @('body 2','body 4','Native mismatch body'),
    @('rules 1','rules 7','Native mismatch rules'),
    @('lights 3','lights 8','Native mismatch lights'),
    @('lights 3','lights 3 | rng 1','Native mismatch rng')
)){
    ($text -replace $fault[0],$fault[1]) | Set-Content -LiteralPath $file
    Confirm-FrameRejection $fault[2] {Read-FrameCapture $run $dir $sha $ref}
}
$text | Set-Content -LiteralPath $file
$run=$plan[0];$dir="$out/1-1-2-1";$sha=$digests[$run.build]
Confirm-FrameRejection 'Wrong executable' {Read-FrameCapture $run $dir $digests.Candidate $ref}
$file="$dir/Saved/Performance.txt"
$text=Get-Content -LiteralPath $file -Raw
foreach($fault in @(
    @('state [0-9]+','state 2','Native mismatch world'),
    @('quality 100%','quality 75%','Wrong quality'),
    @('profile auto','profile auto | memory 0','Wrong mode'),
    @('p95 [0-9.]+','p95 99.00','Wrong percentile')
)){
    ($text -replace $fault[0],$fault[1]) | Set-Content -LiteralPath $file
    Confirm-FrameRejection $fault[2] {Read-FrameCapture $run $dir $sha $ref}
}
$text | Set-Content -LiteralPath $file
$file="$dir/Saved/Performance.csv"
$frames=Get-Content -LiteralPath $file
$frames[0..719] | Set-Content -LiteralPath $file
Confirm-FrameRejection 'Missing intervals' {Read-FrameCapture $run $dir $sha $ref}
$frames[1]=$frames[2];$frames | Set-Content -LiteralPath $file
Confirm-FrameRejection 'Bad frame' {Read-FrameCapture $run $dir $sha $ref}
Write-Output 'PASS offline frame schedule, 64 archived series, synthetic third mode, overlap retry and rejection checks'
