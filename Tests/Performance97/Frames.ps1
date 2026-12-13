[CmdletBinding()]
param([Parameter(Mandatory)][string]$Windows,
      [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Tag='Frames',
      [ValidateSet('Modes','Mixer','Draw','Reuse')][string]$Study='Modes',
      [ValidateRange(1,4)][int]$Rounds=4,[switch]$ReportOnly)
. "$PSScriptRoot/Session.ps1"
$out="$root/Saved/Performance97/$Tag"
$native=& "$root/Intermediate/Native/SocialMemory.exe" --bench 91932 91638
if($LASTEXITCODE -or $native.Count -ne 17){throw 'Run BuildCore -Test first'}
$ref=$native | ConvertFrom-Csv
$rows=@()
$stages=@()
$intervals=@()
$cells=if($Study -eq 'Modes'){
    foreach($rate in '0.25','1','3','10'){
        foreach($seed in 91932,91638){[pscustomobject]@{seed=$seed;rate=$rate;social=0}}
    }
}elseif($Study -eq 'Draw'){
    [pscustomobject]@{seed=91638;rate='10';social=0}
}else{
    foreach($mode in 0,1){[pscustomobject]@{seed=91638;rate='10';social=$mode}}
}
$pattern='^LUMEN_TIMING ([\d.]+) fps avg, p50 ([\d.]+) p95 ([\d.]+) p99 ([\d.]+) ms, >33ms (\d+) of 720 \| live ([\d.]+)x \| population (\d+)\.\.(\d+) \| tick (\d+) \| state (\d+) \| quality (\d+)% tier (\d+) \| tide (\d+) profile auto(?: \| memory (\d+))?\s*$'
foreach($round in 1..$Rounds){
    $index=0
    foreach($cell in $cells){
        $seed=$cell.seed
        $speed=$cell.rate
        $index++
        foreach($attempt in 1..3){
            $tainted=0
            foreach($order in 1,2){
                $arm=($round+$index+$order-1)%2
                $social=if($Study -in 'Mixer','Reuse'){$cell.social}else{$arm}
                $mix=[int]($Study -eq 'Mixer' -and $arm)
                $key="$round-$index-$attempt-$order"
                $dir="$out/$key"
                if($ReportOnly){$load=Import-Csv "$dir/Load.csv" | Select-Object -First 1}
                else{
                    $options=@('-LumeBench','-LumeLive',"-LumeSeed=$seed")
                    if($social){$options+='-LumeSocial'}
                    if($Study -eq 'Reuse' -and $arm){$options+='-LumeReuse97'}
                    $options+=if($speed -eq '0.25'){'-LumeQuarter'}else{"-LumePace$speed"}
                    $load=Invoke-Sea $Windows $dir $options $mix
                }
                $tainted+=[int]$load.overlap
                $report=Get-Content -LiteralPath "$dir/Saved/Performance.txt" -Raw
                if($report -notmatch $pattern -or $Matches[6] -ne $speed){throw "Invalid run $key $report"}
                $r=[pscustomobject][ordered]@{
                    round=$round;cell=$index;attempt=$attempt;order=$order;seed=$seed;speed=$speed;social=$social;mix=$mix
                    fps=$Matches[1];p50=$Matches[2];p95=$Matches[3];p99=$Matches[4];above33=0;above33_333=$Matches[5]
                    min=$Matches[7];max=$Matches[8];tick=$Matches[9];world=$Matches[10];scale=$Matches[11];tier=$Matches[12]
                    tide=$Matches[13];memory=[uint32]$Matches[14];polls=$load.polls;overlap=$load.overlap
                    peakWS=$load.peakWS;maxPrivate=$load.maxPrivate
                }
                $expected=@($ref | Where-Object { $_.seed -eq $seed -and $_.social -eq $social -and $_.tick -eq $r.tick })
                if($expected.Count -ne 1 -or [int]$r.tick -ne (9600+216*[double]$speed)){throw "Wrong tick $key"}
                foreach($field in 'world','tide','memory'){
                    if($expected[0].$field -ne $r.$field){throw "Native mismatch $field $key"}
                }
                $frames=Import-Csv "$dir/Saved/Performance.csv"
                if($frames.Count -ne 720 -or [int]$load.polls -lt 1){throw "Missing data $key"}
                for($i=0;$i -lt 720;$i++){
                    if([int]$frames[$i].frame -ne $i -or [double]$frames[$i].ms -le 0){throw "Invalid interval $key"}
                    if([double]$frames[$i].ms -gt 33){$r.above33++}
                }
                if($Study -eq 'Reuse'){
                    $actual=Get-Content -Raw -LiteralPath "$dir/Saved/Reuse.txt"
                    if($actual -ne "$arm"){throw "Unexpected buffer arm $key"}
                    $r | Add-Member -NotePropertyName reuse -NotePropertyValue $arm
                }
                $rows+=$r
                if($Study -in 'Draw','Reuse'){
                    $stages+=Import-Csv "$dir/Saved/Draw.csv" | Select-Object @{n='run';e={$key}},*
                }
                $intervals+=,$frames.ms
                "$key $seed social=$social mix=$mix overlap=$($r.overlap) $report"
            }
            if($rows[-1].scale -ne $rows[-2].scale -or $rows[-1].tier -ne $rows[-2].tier){throw 'Mismatched quality'}
            $rows | Export-Csv "$out/$Study.csv" -UseQuotes Never
            if(!$tainted){break}
            if($attempt -eq 3){throw 'Competing job, stop timing'}
        }
    }
}
# Columns match the run summary, including both halves of any rejected pair.
if($stages){$stages | Export-Csv "$out/$Study-stages.csv" -UseQuotes Never}
$raw=foreach($i in 0..719){($intervals | ForEach-Object {$_[$i]}) -join ','}
$header=($rows | ForEach-Object {"$($_.round)-$($_.cell)-$($_.attempt)-$($_.order)"}) -join ','
[IO.File]::WriteAllLines("$out/$Study-ms.csv",[string[]](@($header)+$raw))
"PASS $Study $($rows.Count) runs"
