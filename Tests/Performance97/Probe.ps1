[CmdletBinding()]
param([string]$Windows,
      [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Tag='Probe',
      [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$NativeTag='Native',
      [ValidateRange(1,2)][int]$Rounds=2,[switch]$ReportOnly)
. "$PSScriptRoot/Session.ps1"
if(!$Windows){$Windows="$root/Saved/Probe97/Windows"}
$out="$root/Saved/Performance97/$Tag"
$native="$root/Saved/Performance97/$NativeTag/Plain97.exe"
if(!(Test-Path $native)){throw 'Run Native.ps1 first'}
$rows=@()
$events=@()
$jobs=@()
foreach($round in 1..$Rounds){
    foreach($attempt in 1..3){
        $tainted=0
        foreach($order in 1,2){
            $social=($round+$order)%2
            $dir="$out/$round-$attempt-$order"
            if($ReportOnly){$load=Import-Csv "$dir/Load.csv" | Select-Object -First 1}
            else{
                $options=@('-LumeProbe','-LumeBench','-LumeLive','-LumeSeed=91932','-LumeQuarter')
                if($social){$options+='-LumeSocial'}
                $load=Invoke-Sea $Windows $dir $options $true
            }
            if(Test-Path "$dir/Saved/Failure.txt"){throw (Get-Content "$dir/Saved/Failure.txt" -Raw)}
            $tainted+=[int]$load.overlap
            $prefix=@{round=$round;attempt=$attempt;order=$order}
            $jobs+=[pscustomobject]$prefix | Select-Object round,attempt,order,
                @{n='social';e={$social}},@{n='polls';e={$load.polls}},@{n='overlap';e={$load.overlap}},
                @{n='peakWS';e={$load.peakWS}},@{n='maxPrivate';e={$load.maxPrivate}}
            foreach($file in 'Frames','Operations'){
                $table=Import-Csv "$dir/Saved/$file.csv" | Select-Object @{n='round';e={$round}},
                    @{n='attempt';e={$attempt}},@{n='order';e={$order}},*
                if(!$table -or ($table | Where-Object { [int]$_.social -ne $social })){throw "Wrong mode $dir"}
                if($file -eq 'Frames'){
                    $views=if($ReportOnly -and 'journeys' -notin $table.scene){13}else{15}
                    if($table.Count -ne ($views+$social)*7){throw "Incomplete probe $dir"}
                    $rows+=$table
                    $table | Where-Object metric -eq frame | Format-Table social,scene,first,last,seconds,mean,p95
                }else{$events+=$table}
            }
            $rows | Export-Csv "$out/Frames.csv" -UseQuotes Never
            $events | Export-Csv "$out/Operations.csv" -UseQuotes Never
            $jobs | Export-Csv "$out/Jobs.csv" -UseQuotes Never
        }
        if(!$tainted){break}
        if($attempt -eq 3){throw 'Competing job, stop timing'}
    }
}
# Re-simulate all distinct endpoints offline, including elapsed-time play.
$points=($rows+$events) | Group-Object seed,social
$checks=foreach($group in $points){
    $first=$group.Group[0]
    $ticks=$group.Group | ForEach-Object {if($_.event){[int]$_.tick}else{[int]$_.last}} | Sort-Object -Unique
    & $native $first.seed $first.social @ticks
    if($LASTEXITCODE){throw 'Independent simulation failed'}
}
[IO.File]::WriteAllLines("$out/Endpoints.csv",[string[]](@('seed,social,tick,rng,world,tide,memory')+$checks))
"PASS $($jobs.Count) probes, $($checks.Count) endpoints"
