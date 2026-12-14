# Keep the original parser, package launcher and matched-pair summaries.
# Only the new rule needs an additional Shipping report format.
. "$PSScriptRoot/../Performance100/FramesData.ps1"
. "$PSScriptRoot/../Performance100/FramesSession.ps1"

function Get-BodyPlan([bool]$Load){
    # Two orders per pair. Revisit the three 10.0 workload misses while
    # keeping the unchanged modes to one sentinel pair each.
    $cells=@('Ordinary/Busy/1','Social/Busy/1','Working/Busy/0.25')
    if($Load){$cells+='Load/Busy/0.25','Load/Busy/1','Load/Quiet/10'}
    foreach($round in 1,2){
        $cell=0
        foreach($item in $cells){
            $cell++
            $comparison,$scene,$speed=$item.Split('/')
            $seed=if($scene -eq 'Busy'){91638}else{91932}
            foreach($order in 1,2){
                $arm=($round+$cell+$order-1)%2
                $mode=if($comparison -eq 'Load' -and !$arm){'Working'}else{$comparison}
                $build=if($comparison -eq 'Load' -or $arm){'Candidate'}else{'Reference'}
                $flags=@('-LumeBench','-LumeLive',"-LumeSeed=$seed")
                if($mode -eq 'Working'){$flags+='-LumeWorkingShore'}
                if($mode -eq 'Load'){$flags+='-LumeLoad'}
                if($mode -eq 'Social'){$flags+='-LumeSocial'}
                $flags+=if($speed -eq '0.25'){'-LumeQuarter'}else{"-LumePace$speed"}
                [pscustomobject][ordered]@{
                    round=$round;cell=$cell;order=$order;arm=$arm;comparison=$comparison
                    build=$build;mode=$mode;seed=$seed;scene=$scene;speed=$speed;options=$flags -join ' '
                }
            }
        }
    }
}
function Get-BodyEndpoints($Rows,[bool]$Load){
    $archive=Import-Csv -LiteralPath "$PSScriptRoot/../../Notes/Data/10.0/Performance/Endpoints.csv"
    $map=Get-FrameEndpoints @($Rows | Where-Object mode -CNE Load)
    if($archive.Count -ne 24 -or $Rows.Count -ne (24+8*[int]$Load)){throw 'Missing body endpoints'}
    foreach($r in $archive){
        $key="$($r.seed)/$($r.mode)/$($r.speed)"
        foreach($field in $r.PSObject.Properties.Name){
            if($map[$key].$field -cne $r.$field){throw "10.0 drift $key $field"}
        }
    }
    foreach($r in ($Rows | Where-Object mode -CEQ Load)){
        $prior=$map["$($r.seed)/Working/$($r.speed)"]
        if(!$prior -or $r.tick -cne $prior.tick -or $r.memory -cne '0' -or
           $r.rules -cne '3039877024'){throw 'Invalid rule 101 endpoint'}
        foreach($field in 'min','max','world','tide','rng','body','lights'){
            if($r.$field -notmatch '^\d+$' -or [uint64]$r.$field -gt [uint32]::MaxValue){throw "Invalid load $field"}
        }
        if([int]$r.min -gt [int]$r.max -or [int]$r.max -gt 256 -or $r.body -eq '0' -or $r.lights -eq '0'){
            throw 'Invalid load population or hashes'
        }
        $map.Add("$($r.seed)/Load/$($r.speed)",$r)
    }
    return $map
}
function Read-LoadCapture($Run,[string]$Dir,[string]$Digest,$Endpoints){
    $ref=$Endpoints["$($Run.seed)/Load/$($Run.speed)"]
    $job=@(Import-Csv -LiteralPath "$Dir/Load.csv")
    if(!$ref -or $job.Count -ne 1){throw "Missing load record $Dir"}
    $job=$job[0]
    if($Run.build -cnotin 'Candidate','Reference' -or $job.build -cne $Run.build -or
       $job.sha256 -ne $Digest -or $job.options -cne $Run.options){
        throw "Wrong load executable or flags $Dir"
    }
    foreach($field in 'overlap','polls','peakWS','maxPrivate'){
        if($job.$field -notmatch '^\d+$'){throw "Invalid monitor $field"}
    }
    if([int]$job.polls -lt 2 -or [int]$job.overlap -gt [int]$job.polls -or
       [long]$job.peakWS -le 0 -or [long]$job.maxPrivate -le 0){throw "Missing load monitoring $Dir"}
    $scale,$tier=switch($Run.speed){'10'{75;2} '3'{87;1} default{100;0}}
    $end=" | live $($Run.speed)x | population $($ref.min)..$($ref.max) | tick $($ref.tick) | state $($ref.world)"+
        " | quality $scale% tier $tier | tide $($ref.tide) profile auto | shore 101 rules $($ref.rules) body $($ref.body) lights $($ref.lights)"
    $pattern='^LUMEN_TIMING (\d+\.\d{2}) fps avg, p50 (\d+\.\d{2}) p95 (\d+\.\d{2}) p99 (\d+\.\d{2}) ms, >33ms (\d+) of 720'+
        [regex]::Escape($end)+'(?: \| rng ('+$ref.rng+'))?\s*$'
    if((Get-Content -LiteralPath "$Dir/Saved/Performance.txt" -Raw) -cnotmatch $pattern){throw "Wrong load endpoint $Dir"}
    $m=$Matches
    $frames=Import-Csv -LiteralPath "$Dir/Saved/Performance.csv"
    if($frames.Count -ne 720){throw "Missing frames $Dir"}
    $values=[double[]]::new(720)
    $sum=0.0
    $slow=$lower=$upper=0
    for($i=0;$i -lt 720;$i++){
        $v=[double]$frames[$i].ms
        if($frames[$i].frame -cne "$i" -or $frames[$i].ms -notmatch '^\d+\.\d{4}$' -or
           ![double]::IsFinite($v) -or $v -le 0){throw "Bad frame $i in $Dir"}
        $values[$i]=$v
        $sum+=$v
        if($v -gt 33){$slow++}
        if($v -gt 33.333){$lower++}
        if($v -ge 33.333){$upper++}
    }
    $mean=$sum/720
    $fps=[double]$m[1]
    if([int]$m[5] -lt $lower -or [int]$m[5] -gt $upper -or
       $fps -lt 1000/($mean+.00005)-.00501 -or $fps -gt 1000/($mean-.00005)+.00501){throw "Bad frame summary $Dir"}
    [array]::Sort($values)
    foreach($rank in 360,684,712){
        $column=@{360=2;684=3;712=4}[$rank]
        if([math]::Abs($values[$rank]-[double]$m[$column]) -gt .005051){throw "Wrong percentile $Dir"}
    }
    $row=[pscustomobject][ordered]@{
        round=$Run.round;cell=$Run.cell;order=$Run.order;comparison=$Run.comparison;arm=$Run.arm
        build=$Run.build;mode=$Run.mode;scene=$Run.scene;seed=$Run.seed;speed=$Run.speed
        mean=$mean;fps=$fps;p50=[double]$m[2];p95=[double]$m[3];p99=[double]$m[4]
        above33=$slow;above33_333=[int]$m[5];fixedTicksPerSecond=16000*[double]$Run.speed/(60*$mean)
        min=$ref.min;max=$ref.max;tick=$ref.tick;world=$ref.world;tide=$ref.tide;memory=0
        scale=$scale;tier=$tier;rules=$ref.rules;body=$ref.body;lights=$ref.lights;rng=$m[6]
        polls=[int]$job.polls;overlap=[int]$job.overlap;peakWS=$job.peakWS;maxPrivate=$job.maxPrivate
        sha256=$job.sha256
    }
    [pscustomobject]@{row=$row;intervals=$frames.ms}
}
function Invoke-BodyFrames($Plan,[string]$Out,$Binaries,$Digests,$Endpoints,[switch]$ReportOnly){
    $rows=@()
    $times=@()
    for($i=0;$i -lt $Plan.Count;$i+=2){
        foreach($attempt in 1..3){
            $pair=foreach($r in $Plan[$i..($i+1)]){
                $key="$($r.round)-$($r.cell)-$attempt-$($r.order)"
                $dir="$Out/$key"
                if(!$ReportOnly){Invoke-FrameTrial $r $dir $Binaries[$r.build] $Digests[$r.build]}
                $capture=if($r.mode -eq 'Load'){Read-LoadCapture $r $dir $Digests[$r.build] $Endpoints}
                         else{Read-FrameCapture $r $dir $Digests[$r.build] $Endpoints}
                $times+=,$capture.intervals
                $capture.row | Add-Member -NotePropertyMembers @{run=$key;attempt=$attempt}
                $capture.row
            }
            $clean=($pair[0].overlap+$pair[1].overlap) -eq 0
            foreach($r in $pair){$r | Add-Member -NotePropertyName accepted -NotePropertyValue ([int]$clean)}
            $rows+=$pair
            $rows | Export-Csv -LiteralPath "$Out/Frames.csv" -UseQuotes AsNeeded
            if($clean){break}
            if($attempt -eq 3){throw "Three contaminated pairs at $key"}
        }
    }
    $dirs=@(Get-ChildItem -LiteralPath $Out -Directory | Where-Object Name -Match '^\d+-\d+-\d+-\d+$')
    if($dirs.Count -ne $rows.Count){throw 'Unexpected trial directories'}
    $lines=foreach($i in 0..719){($times | ForEach-Object {$_[$i]}) -join ','}
    [IO.File]::WriteAllLines("$Out/Frames-ms.csv",[string[]](@($rows.run -join ',')+$lines))
    Write-FrameSummary $rows $Out
}
