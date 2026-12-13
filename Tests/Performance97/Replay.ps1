# Check current physics against archived outcomes, without sampling frame times.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Reader)
$ErrorActionPreference='Stop'
$data="$PSScriptRoot/../../Notes/Data/9.7"
$diagnostics=Import-Csv "$data/Endpoints.csv"
$frames=Import-Csv "$data/Modes.csv"
if($diagnostics.Count -ne 31 -or $frames.Count -ne 64){throw 'Incomplete 9.7 reference data'}

# A step to the largest requested tick visits all earlier points on that path.
# Some fixed-step windows overlap the separate elapsed-time and observer tests.
$actual=@{}
foreach($group in (($diagnostics+$frames) | Group-Object seed,social)){
    $first=$group.Group[0]
    $ticks=$group.Group | ForEach-Object {[int]$_.tick} | Sort-Object -Unique
    $lines=@(& $Reader $first.seed $first.social @ticks)
    if($LASTEXITCODE -or $lines.Count -ne $ticks.Count){throw "Replay failed for $($group.Name)"}
    foreach($row in ($lines | ConvertFrom-Csv -Header seed,social,tick,rng,world,tide,memory)){
        $key="$($row.seed)/$($row.social)/$($row.tick)"
        $actual.Add($key,$row)
    }
}
if($actual.Count -ne 37){throw 'Expected 37 distinct replay states'}
foreach($expected in ($diagnostics+$frames)){
    $key="$($expected.seed)/$($expected.social)/$($expected.tick)"
    if(!$actual.ContainsKey($key)){throw "Missing replay result for $key"}
    foreach($field in 'world','tide','memory','rng'){
        if($field -eq 'rng' -and !$expected.PSObject.Properties['rng']){continue}
        $value=$actual[$key].$field
        if($value -cne $expected.$field){
            throw "Seed/rule/tick $key has $field $value, expected $($expected.$field)"
        }
    }
}
"PASS $($actual.Count) distinct native states, 31 diagnostic and 64 fixed-step references"
