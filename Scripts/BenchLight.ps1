# Alternate the order within a pair, using the same scenes as the release checks.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Baseline,
    [Parameter(Mandatory)][string]$Windows,
    [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Tag='LivingLight',
    [ValidateRange(1,20)][int]$Pairs=3,
    [switch]$ReportOnly
)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$records=@()
$expected=@{}
for($pair=1;$pair -le $Pairs;$pair++){
    $run="${Tag}_$pair"
    $reverse=$pair%2 -eq 0
    if(!$ReportOnly){
        & "$PSScriptRoot/Verify6.ps1" -Windows $Windows -Baseline $Baseline -Wild -Bench -Tag $run -ReversePair:$reverse
    }
    foreach($speed in 1,3,10){
        # Verify6 uses the historical directory name Five for any baseline.
        foreach($name in 'Five','Wild'){
            $dir=Join-Path $root "Saved/Checks/$run/$name$speed"
            $reports=@(Get-ChildItem -LiteralPath $dir -File -Recurse -Filter Performance.txt)
            if($reports.Count -ne 1){throw "Expected one report in $dir"}
            $samples=Import-Csv -LiteralPath (Join-Path $reports[0].DirectoryName 'Performance.csv')
            if($samples.Count -ne 720){throw "Incomplete timing sample in $dir"}
            $line=Get-Content -LiteralPath $reports[0].FullName -Raw
            $rx='^LUMEN_TIMING ([\d.]+) fps avg, p50 ([\d.]+) p95 ([\d.]+) p99 ([\d.]+) ms, >33ms (\d+) of 720 \| live (\d+)x \| population (\d+)\.\.(\d+) \| tick (\d+) \| state (\d+) \| quality (\d+)% tier (\d+)(?: \| tide (\d+) profile (\w+))?\s*$'
            if($line -notmatch $rx -or [int]$Matches[6] -ne $speed){throw "Unexpected timing in $dir"}
            $isNew=$name -eq 'Wild'
            if($isNew -and $Matches[14] -ne 'auto'){throw 'Expected an Auto run with ecology digest'}
            $row=[pscustomobject][ordered]@{
                pair=$pair
                order=if($isNew -ne $reverse){2}else{1}
                build=if($isNew){'candidate'}else{'baseline'}
                speed=$speed
                fps=$Matches[1];p50=$Matches[2];p95=$Matches[3];p99=$Matches[4];late=$Matches[5]
                min=$Matches[7];max=$Matches[8];tick=$Matches[9];world=$Matches[10]
                scale=$Matches[11];tier=$Matches[12];tide=$Matches[13]
            }
            if(!$expected.ContainsKey($speed)){$expected[$speed]=$row}
            foreach($field in 'min','max','tick','world','scale','tier'){
                if($row.$field -ne $expected[$speed].$field){throw "$field differs in $dir"}
            }
            $records+=$row
        }
    }
}
foreach($speed in 1,3,10){
    $digests=@($records | Where-Object { $_.speed -eq $speed -and $_.tide } | Select-Object -ExpandProperty tide -Unique)
    if($digests.Count -ne 1){throw "Ecology differs at ${speed}x"}
}
$records | Sort-Object pair,speed,order | Export-Csv -Encoding utf8 -Path "$root/Saved/Checks/$Tag.csv"
"PASS $Pairs pairs per speed, matched state and detail at 1x, 3x and 10x"
