# Use the existing 1080p launcher, host overlap monitor and archived
# endpoint checks. Both builds run the same rules in every pair.
. "$PSScriptRoot/../Performance101/Frames.ps1"

function Get-GatePlan([bool]$Quick){
    $cells='3/91932/0.25','4/91932/0.25','3/91638/0.25','4/91638/0.25',
           '3/91638/1','4/91638/1','100/91638/0.25','101/91638/0.25'
    $modes=@{'3'='Ordinary';'4'='Social';'100'='Working';'101'='Load'}
    $switches=@{'4'='-LumeSocial';'100'='-LumeWorkingShore';'101'='-LumeLoad'}
    foreach($round in 1,2){
        $cell=0
        foreach($item in $cells){
            $cell++
            if($Quick -and $cell -le 4){continue}
            $rule,$seed,$speed=$item.Split('/')
            $flags=@('-LumeBench','-LumeLive',"-LumeSeed=$seed")
            if($switches[$rule]){$flags+=$switches[$rule]}
            $flags+=if($speed -eq '1'){'-LumePace1'}else{'-LumeQuarter'}
            foreach($order in 1,2){
                $arm=($round+$cell+$order-1)%2
                [pscustomobject]@{
                    round=$round;cell=$cell;order=$order;arm=$arm;rule=$rule
                    comparison=$modes[$rule];mode=$modes[$rule];seed=$seed;speed=$speed
                    scene=if($seed -eq '91638'){'Busy'}else{'Quiet'}
                    build=if($arm){'Candidate'}else{'Reference'}
                    options=$flags -join ' '
                }
            }
        }
    }
}
function Get-GateEndpoints {
    $data="$PSScriptRoot/../../Notes/Data"
    $map=Get-FrameEndpoints (Import-Csv "$data/10.0/Performance/Endpoints.csv")
    # The body study was introduced in 10.1. Both accepted orders must
    # agree on the endpoint before either new binary can be compared.
    $load=@(Import-Csv "$data/10.1/Performance/Frames.csv" | Where-Object {
        $_.mode -eq 'Load' -and $_.seed -eq '91638' -and $_.speed -eq '0.25' -and $_.accepted -eq '1'
    })
    if($load.Count -ne 2 -or $load[0].order -eq $load[1].order -or $load[0].rules -ne '3039877024'){
        throw 'Missing rule 101 reference'
    }
    foreach($k in 'min','max','tick','world','tide','memory','rules','body','lights','sha256'){
        if(!$load[0].$k -or $load[0].$k -cne $load[1].$k){throw "Rule 101 archive mismatch $k"}
    }
    $map['91638/Load/0.25']=$load[0]
    return $map
}
function Read-GateSample($Run,$Dir,$Digest,$Map){
    if($Run.mode -ne 'Load'){return Read-FrameCapture $Run $Dir $Digest $Map}
    if($Run.build -eq 'Candidate'){return Read-LoadCapture $Run $Dir $Digest $Map}
    # The 10.1 load reader permits only the candidate build. Here a
    # reference build must pass exactly the same identity and quality tests.
    $job=@(Import-Csv -LiteralPath "$Dir/Load.csv")
    if($job.Count -ne 1){throw "Missing load log $Dir"}
    $job=$job[0]
    if($job.build -cne $Run.build -or $job.sha256 -ne $Digest -or $job.options -cne $Run.options -or
       $job.overlap -notmatch '^\d+$' -or [int]$job.polls -lt 2 -or [int]$job.overlap -gt [int]$job.polls -or
       [long]$job.peakWS -le 0 -or [long]$job.maxPrivate -le 0){throw "Wrong load log $Dir"}
    $ref=$Map["$($Run.seed)/Load/$($Run.speed)"]
    $suffix=" | live 0.25x | population $($ref.min)..$($ref.max) | tick 9654 | state $($ref.world)"+
        " | quality 100% tier 0 | tide $($ref.tide) profile auto | shore 101 rules $($ref.rules) body $($ref.body) lights $($ref.lights)"
    $pattern='^LUMEN_TIMING (\d+\.\d{2}) fps avg, p50 (\d+\.\d{2}) p95 (\d+\.\d{2}) p99 (\d+\.\d{2}) ms, >33ms (\d+) of 720'+[regex]::Escape($suffix)+'\s*$'
    if((Get-Content "$Dir/Saved/Performance.txt" -Raw) -cnotmatch $pattern){throw "Rule 101 endpoint changed $Dir"}
    $m=$Matches
    $frames=Import-Csv "$Dir/Saved/Performance.csv"
    if($frames.Count -ne 720){throw "Missing intervals $Dir"}
    $values=[double[]]::new(720)
    $sum=0.0
    $slow=$lower=$upper=0
    foreach($i in 0..719){
        $v=[double]$frames[$i].ms
        if($frames[$i].frame -cne "$i" -or $frames[$i].ms -notmatch '^\d+\.\d{4}$' -or
           ![double]::IsFinite($v) -or $v -le 0){throw "Invalid frame $i in $Dir"}
        $values[$i]=$v;$sum+=$v
        if($v -gt 33){$slow++}
        if($v -gt 33.333){$lower++}
        if($v -ge 33.333){$upper++}
    }
    [array]::Sort($values)
    $mean=$sum/720
    $fps=[double]$m[1]
    if([int]$m[5] -lt $lower -or [int]$m[5] -gt $upper -or
       $fps -lt 1000/($mean+.00005)-.00501 -or $fps -gt 1000/($mean-.00005)+.00501){throw "Bad frame summary $Dir"}
    foreach($rank in 360,684,712){
        $index=@{360=2;684=3;712=4}[$rank]
        if([math]::Abs($values[$rank]-[double]$m[$index]) -gt .005051){throw "Wrong percentile $Dir"}
    }
    $r=$Run.PSObject.Copy()
    $r | Add-Member -NotePropertyMembers @{
        fps=$fps;mean=$mean;p50=[double]$m[2];p95=[double]$m[3];p99=[double]$m[4]
        above33=$slow;above33_333=[int]$m[5];fixedTicksPerSecond=16000*.25/(60*$mean)
        min=$ref.min;max=$ref.max;tick=$ref.tick;world=$ref.world;tide=$ref.tide;memory=0
        scale=100;tier=0;rules=$ref.rules;body=$ref.body;lights=$ref.lights;rng=$null
        polls=[int]$job.polls;overlap=[int]$job.overlap;peakWS=$job.peakWS;maxPrivate=$job.maxPrivate;sha256=$Digest
    }
    [pscustomobject]@{row=$r;intervals=$frames.ms}
}

function Invoke-GatePairs($Plan,$Out,$Seal,[switch]$Measure){
    $map=Get-GateEndpoints
    $rows=@();$series=@()
    for($i=0;$i -lt $Plan.Count;$i+=2){
        foreach($try in 1..3){
            $pair=foreach($r in $Plan[$i..($i+1)]){
                $id="$($r.round)-$($r.cell)-$try-$($r.order)"
                $dir="$Out/$id"
                $digest=$Seal.hashes[$r.build]
                if($Measure){Invoke-FrameTrial $r $dir $Seal.paths[$r.build] $digest}
                $sample=Read-GateSample $r $dir $digest $map
                $series+=,$sample.intervals
                $sample.row | Add-Member -NotePropertyMembers @{rule=$r.rule;run=$id;attempt=$try} -Force
                $sample.row
            }
            $clean=($pair[0].overlap+$pair[1].overlap) -eq 0
            foreach($r in $pair){$r | Add-Member -NotePropertyName accepted -NotePropertyValue ([int]$clean)}
            $rows+=$pair
            if($clean){break}
            if($try -eq 3){throw "Three contaminated pairs at $id"}
        }
    }
    $dirs=@(Get-ChildItem -LiteralPath $Out -Directory)
    if($dirs.Count -ne $rows.Count){throw 'Unexpected trial directories'}
    $rows | Export-Csv "$Out/Frames.csv" -UseQuotes AsNeeded
    $lines=foreach($i in 0..719){($series | ForEach-Object {$_[$i]}) -join ','}
    [IO.File]::WriteAllLines("$Out/Frames-ms.csv",[string[]](@($rows.run -join ',')+$lines))
    $null=Write-FrameSummary $rows $Out
    $summary=Import-Csv "$Out/Summary.csv"
    foreach($s in $summary){
        $run=$rows | Where-Object {$_.cell -eq $s.cell -and $_.arm -eq $s.arm -and $_.accepted} | Select-Object -First 1
        foreach($field in 'rule','sha256','tick','world','tide','memory','rules','body','lights'){
            $s | Add-Member -NotePropertyName $field -NotePropertyValue $run.$field
        }
        # Avoid turning a ratio of exactly 1.10 into a failure through
        # binary rounding of the two within-pair percentage changes.
        $s.pairedP95ChangePct=[math]::Round([double]$s.pairedP95ChangePct,10)
        $s.over10=[int]($s.pairedP95ChangePct -gt 10)
    }
    $summary | Export-Csv "$Out/Summary.csv" -UseQuotes AsNeeded
    $files=foreach($file in 'Frames.csv','Frames-ms.csv','Pairs.csv','Summary.csv'){
        [pscustomobject]@{file=$file;sha256=(Get-FileHash "$Out/$file").Hash;head=$Seal.head
            reference=$Seal.hashes.Reference;candidate=$Seal.hashes.Candidate}
    }
    $files | Export-Csv "$Out/Hashes.csv" -UseQuotes Never
    $summary | Where-Object arm -EQ '1' | Select-Object rule,scene,speed,pairedP95ChangePct,over10
    if($summary.over10 -contains 1){throw "Paired median p95 exceeded 10%. See $Out/Summary.csv"}
}
