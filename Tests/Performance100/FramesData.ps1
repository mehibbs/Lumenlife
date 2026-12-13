# Full matrix in priority order. Keep cell numbers and direction stable
# when selecting a subset. Arm 0 is the denominator of each paired change.
function Get-FramePlan($Config){
    $cells=@('Quiet/0.25','Busy/0.25','Busy/1','Quiet/1','Quiet/3','Busy/3','Quiet/10','Busy/10')
    $seeds=@{Quiet=91932;Busy=91638}
    foreach($round in 1..$Config.rounds){
        $index=0
        foreach($cell in $cells){
            $scene,$speed=$cell.Split('/')
            foreach($comparison in 'Ordinary','Social','Working'){
                $index++
                if($Config.smoke -and $index -gt 9){continue}
                if($scene -notin $Config.scenes -or $speed -notin $Config.speeds -or
                   $comparison -notin $Config.comparison){continue}
                foreach($order in 1,2){
                    $arm=($round+$order+[int]($scene -eq 'Busy'))%2
                    $build=if($arm -or $comparison -eq 'Working'){'Candidate'}else{'Reference'}
                    $mode=if(!$arm -and $comparison -eq 'Working'){'Ordinary'}else{$comparison}
                    $options=@('-LumeBench','-LumeLive',"-LumeSeed=$($seeds[$scene])")
                    if($mode -eq 'Social'){$options+='-LumeSocial'}
                    if($mode -eq 'Working'){$options+='-LumeWorkingShore'}
                    $options+=if($speed -eq '0.25'){'-LumeQuarter'}else{"-LumePace$speed"}
                    [pscustomobject][ordered]@{
                        round=$round;cell=$index;order=$order;comparison=$comparison;arm=$arm
                        build=$build;mode=$mode;scene=$scene;seed=$seeds[$scene];speed=$speed
                        options=$options -join ' '
                    }
                }
            }
        }
    }
}
function Get-FrameEndpoints($Rows){
    if($Rows.Count -ne 24){throw 'Need 24 independent native endpoints'}
    $map=@{}
    foreach($r in $Rows){
        $key="$($r.seed)/$($r.mode)/$($r.speed)"
        if($r.seed -notin '91932','91638' -or $r.mode -cnotin 'Ordinary','Social','Working' -or
           $r.speed -notin '0.25','1','3','10'){throw "Unknown endpoint $key"}
        foreach($field in 'tick','world','tide','memory','rng','min','max','rules','body','lights'){
            if($r.$field -notmatch '^[0-9]+$' -or [uint64]$r.$field -gt [uint32]::MaxValue){throw "Bad $field at $key"}
        }
        if([int]$r.tick -ne 9600+216*[double]$r.speed -or [int]$r.min -gt [int]$r.max -or
           [int]$r.max -gt 256 -or ([uint32]$r.memory -ne 0) -ne ($r.mode -eq 'Social')){throw "Wrong endpoint $key"}
        foreach($field in 'rules','body','lights'){
            if(([uint32]$r.$field -ne 0) -ne ($r.mode -eq 'Working')){throw "Wrong native $field at $key"}
        }
        $map.Add($key,$r)
    }
    # No change to the two historical ecologies is admissible.
    $archive=Import-Csv -LiteralPath "$PSScriptRoot/../../Notes/Data/9.7/Modes.csv"
    if($archive.Count -ne 64){throw 'Incomplete 9.7 archive'}
    foreach($a in $archive){
        $mode=if([int]$a.social){'Social'}else{'Ordinary'}
        $key="$($a.seed)/$mode/$($a.speed)"
        foreach($field in 'tick','world','tide','memory','min','max'){
            if($map[$key].$field -cne $a.$field){throw "Legacy $field changed at $key"}
        }
    }
    return $map
}
function Read-FrameCapture($Run,[string]$Dir,[string]$Digest,$Endpoints){
    $load=@(Import-Csv -LiteralPath "$Dir/Load.csv")
    if($load.Count -ne 1){throw "Missing load record $Dir"}
    $load=$load[0]
    if($load.sha256 -ne $Digest -or $load.build -cne $Run.build -or $load.options -cne $Run.options){
        throw "Wrong executable or launch flags $Dir"
    }
    foreach($field in 'polls','overlap','peakWS','maxPrivate'){
        if($load.$field -notmatch '^[0-9]+$'){throw "Invalid $field $Dir"}
    }
    if([int]$load.polls -lt 2 -or [int]$load.overlap -gt [int]$load.polls -or
       [long]$load.peakWS -le 0 -or [long]$load.maxPrivate -le 0){throw "Invalid monitoring $Dir"}

    $pattern='^LUMEN_TIMING ([0-9]+\.[0-9]{2}) fps avg, p50 ([0-9]+\.[0-9]{2}) p95 ([0-9]+\.[0-9]{2}) p99 ([0-9]+\.[0-9]{2}) ms, >33ms ([0-9]+) of 720'+
        ' \| live ([0-9.]+)x \| population ([0-9]+)\.\.([0-9]+) \| tick ([0-9]+) \| state ([0-9]+) \| quality ([0-9]+)% tier ([0-9]+)'+
        ' \| tide ([0-9]+) profile auto(?: \| memory ([0-9]+))?(?: \| shore 100 rules ([0-9]+) body ([0-9]+) lights ([0-9]+))?(?: \| rng ([0-9]+))?\s*$'
    $report=Get-Content -LiteralPath "$Dir/Saved/Performance.txt" -Raw
    if($report -cnotmatch $pattern){throw "Invalid Shipping report $Dir"}
    $m=$Matches
    $key="$($Run.seed)/$($Run.mode)/$($Run.speed)"
    $ref=$Endpoints[$key]
    if(!$ref -or $m[6] -cne $Run.speed -or $m.ContainsKey(14) -ne ($Run.mode -eq 'Social')){
        throw "Wrong mode or speed $key $Dir"
    }
    $scale,$tier=switch($Run.speed){'10'{75;2} '3'{87;1} default{100;0}}
    if([int]$m[11] -ne $scale -or [int]$m[12] -ne $tier){throw "Wrong quality $Dir"}
    $reported=@{min=$m[7];max=$m[8];tick=$m[9];world=$m[10];tide=$m[13];memory=([uint32]$m[14]).ToString()}
    if($m.ContainsKey(15)){
        if($Run.mode -ne 'Working'){throw "Unexpected shore suffix $Dir"}
        $reported.rules=$m[15];$reported.body=$m[16];$reported.lights=$m[17]
    }elseif($Run.mode -eq 'Working'){throw "Missing Working Shore hashes $Dir"}
    if($m.ContainsKey(18)){$reported.rng=$m[18]}
    foreach($field in $reported.Keys){
        if($reported[$field] -cne $ref.$field){throw "Native mismatch $field $key $Dir"}
    }
    $frames=Import-Csv -LiteralPath "$Dir/Saved/Performance.csv"
    if($frames.Count -ne 720){throw "Missing intervals $Dir"}
    $values=[double[]]::new(720)
    $sum=0.0
    $above=$lower=$upper=0
    for($i=0;$i -lt 720;$i++){
        if($frames[$i].frame -cne "$i" -or $frames[$i].ms -notmatch '^[0-9]+\.[0-9]{4}$'){
            throw "Bad frame $i in $Dir"
        }
        $v=[double]$frames[$i].ms
        if(![double]::IsFinite($v) -or $v -le 0){throw "Invalid interval $i in $Dir"}
        $values[$i]=$v
        $sum+=$v
        if($v -gt 33){$above++}
        if($v -gt 33.333){$lower++}
        if($v -ge 33.333){$upper++}
    }
    # The engine counts >33.333 before rounding each interval to four decimals.
    $late=[int]$m[5]
    $mean=$sum/720
    $fps=[double]$m[1]
    if($late -lt $lower -or $late -gt $upper -or
       $fps -lt 1000/($mean+.00005)-.00501 -or $fps -gt 1000/($mean-.00005)+.00501){
        throw "Inconsistent FPS or tail count $Dir"
    }
    [array]::Sort($values)
    foreach($rank in 360,684,712){
        $column=@{360=2;684=3;712=4}[$rank]
        if([math]::Abs($values[$rank]-[double]$m[$column]) -gt .005051){throw "Wrong percentile $rank in $Dir"}
    }
    $row=[pscustomobject][ordered]@{
        round=$Run.round;cell=$Run.cell;order=$Run.order;comparison=$Run.comparison;arm=$Run.arm
        build=$Run.build;mode=$Run.mode;scene=$Run.scene;seed=$Run.seed;speed=$Run.speed
        mean=$mean;fps=$fps;p50=[double]$m[2];p95=[double]$m[3];p99=[double]$m[4]
        above33=$above;above33_333=$late;fixedTicksPerSecond=16000*[double]$Run.speed/(60*$mean)
        min=$ref.min;max=$ref.max;tick=$ref.tick;world=$ref.world;tide=$ref.tide;memory=$ref.memory
        scale=$scale;tier=$tier;rules=$m[15];body=$m[16];lights=$m[17];rng=$m[18]
        polls=[int]$load.polls;overlap=[int]$load.overlap;peakWS=$load.peakWS;maxPrivate=$load.maxPrivate
        sha256=$load.sha256
    }
    return [pscustomobject]@{row=$row;intervals=$frames.ms}
}
function Get-FrameMedian([double[]]$Values){
    [array]::Sort($Values)
    ($Values[($Values.Count-1) -shr 1]+$Values[$Values.Count -shr 1])/2
}
function Write-FrameSummary($Rows,[string]$Out){
    $pairs=foreach($group in ($Rows | Where-Object accepted | Group-Object round,cell)){
        $a,$b=$group.Group | Sort-Object arm
        if($group.Count -ne 2 -or $a.arm -ne 0 -or $b.arm -ne 1 -or $a.attempt -ne $b.attempt){
            throw "Incomplete clean pair $($group.Name)"
        }
        [pscustomobject][ordered]@{
            round=$a.round;cell=$a.cell;comparison=$a.comparison;scene=$a.scene;seed=$a.seed;speed=$a.speed
            control=$a.run;trial=$b.run;meanChangePct=100*($b.mean/$a.mean-1)
            p95ChangePct=100*($b.p95/$a.p95-1)
        }
    }
    $pairs | Export-Csv -LiteralPath "$Out/Pairs.csv" -UseQuotes AsNeeded
    $summary=foreach($group in ($pairs | Group-Object cell)){
        $p=$group.Group[0]
        $change=Get-FrameMedian $group.Group.p95ChangePct
        foreach($arm in 0,1){
            $runs=@($Rows | Where-Object {$_.accepted -and $_.cell -eq $p.cell -and $_.arm -eq $arm})
            [pscustomobject][ordered]@{
                cell=$p.cell;comparison=$p.comparison;scene=$p.scene;seed=$p.seed;speed=$p.speed
                arm=$arm;build=$runs[0].build;mode=$runs[0].mode;rounds=$runs.Count
                mean=Get-FrameMedian $runs.mean;fps=Get-FrameMedian $runs.fps
                p50=Get-FrameMedian $runs.p50;p95=Get-FrameMedian $runs.p95;p99=Get-FrameMedian $runs.p99
                above33=($runs | Measure-Object above33 -Sum).Sum
                above33_333=($runs | Measure-Object above33_333 -Sum).Sum
                min=$runs[0].min;max=$runs[0].max
                fixedTicksPerSecond=Get-FrameMedian $runs.fixedTicksPerSecond
                pairedP95ChangePct=$change;over10=[int]($change -gt 10)
            }
        }
    }
    $summary | Export-Csv -LiteralPath "$Out/Summary.csv" -UseQuotes AsNeeded
    $summary | Where-Object arm | Select-Object comparison,scene,speed,rounds,pairedP95ChangePct,over10
}
function Invoke-FrameMatrix($Plan,[string]$Out,$Binaries,$Digests,$Endpoints,[switch]$ReportOnly){
    $rows=[Collections.Generic.List[object]]::new()
    $times=[Collections.Generic.List[object]]::new()
    for($j=0;$j -lt $Plan.Count;$j+=2){
        foreach($attempt in 1..3){
            $pair=foreach($r in $Plan[$j..($j+1)]){
                $key="$($r.round)-$($r.cell)-$attempt-$($r.order)"
                $dir="$Out/$key"
                if(!$ReportOnly){Invoke-FrameTrial $r $dir $Binaries[$r.build] $Digests[$r.build]}
                $capture=Read-FrameCapture $r $dir $Digests[$r.build] $Endpoints
                $times.Add($capture.intervals)
                $capture.row | Add-Member -NotePropertyMembers @{run=$key;attempt=$attempt}
                $capture.row
            }
            $clean=($pair[0].overlap+$pair[1].overlap) -eq 0
            foreach($row in $pair){
                $row | Add-Member -NotePropertyName accepted -NotePropertyValue ([int]$clean)
                $rows.Add($row)
            }
            $rows | Export-Csv -LiteralPath "$Out/Frames.csv" -UseQuotes AsNeeded
            if($clean){break}
            if($attempt -eq 3){throw "Three contaminated attempts for $key"}
            Write-Warning "Overlap in $key. Repeating both arms."
        }
    }
    if(@($rows | Where-Object accepted).Count -ne $Plan.Count){throw 'Incomplete schedule'}
    $dirs=@(Get-ChildItem -LiteralPath $Out -Directory | Where-Object Name -Match '^\d+-\d+-\d+-\d+$')
    if($dirs.Count -ne $rows.Count){throw 'Unexpected trial directories'}
    # Preserve raw capture order for every attempt, including rejected pairs.
    $lines=foreach($i in 0..719){($times | ForEach-Object {$_[$i]}) -join ','}
    [IO.File]::WriteAllLines("$Out/Frames-ms.csv",[string[]](@($rows.run -join ',')+$lines))
    Write-FrameSummary $rows $Out
    Write-Host "PASS $($Plan.Count) clean records, $($rows.Count-$Plan.Count) discarded. Fixed steps only."
}
