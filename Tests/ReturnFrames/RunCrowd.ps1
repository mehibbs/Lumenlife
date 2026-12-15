#requires -Version 7.4
[CmdletBinding()]
param(
    [ValidateSet('Check','Prepare','Measure','Batch','Report','Recover','Noise')][string]$Phase='Check',
    [ValidatePattern('^[A-Za-z0-9_-]{1,40}$')][string]$Tag,
    [ValidateSet('11.2','12.8','12.9')][string]$Baseline,
    [string]$Prior,
    [string]$Candidate,
    [ValidatePattern('^[0-9a-fA-F]{40}$')][string]$CandidateCommit,
    [ValidatePattern('^[0-9a-fA-F]{64}$')][string]$CandidateSHA256,
    [string]$Taste,
    [ValidatePattern('^[A-Za-z0-9_-]{1,40}$')][string]$Operator,
    [ValidateRange(0,4)][int]$Round=0,
    [switch]$Priority,
    [ValidatePattern('^(?:(?:1|2|3|4|100|101|110|112)-(?:91932|91638)-(?:0\.25|1|3|10)(?:,|$))+$')][string]$Cells,
    [switch]$Repeat,
    [string]$Pair,
    [string]$Reason
)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot/../Performance100/FramesSession.ps1"
. "$PSScriptRoot/../FormsDelivery/Session.ps1"
. "$PSScriptRoot/../FormsDelivery/Measure.ps1"
. "$PSScriptRoot/Session.ps1"
. "$PSScriptRoot/Measure.ps1"
$root = (Resolve-Path -LiteralPath "$PSScriptRoot/../..").Path
# Route all receipts to fresh crowd tags. Reuse the sealed pair, report
# and native readers unchanged, including the original comparison arms.
$base = "$root/Saved/ReturnFrames/Crowd"
[Switch]$TenOnly = $false
$archives = @{
    '11.2'=$releases.A
    '12.8'=$releases.B
    '12.9'=@{
        revision='f53d4b3929b6b65edce7b179140dddc56ff57cef'
        shipping='C65547CC5CED8974AA3E14639141ACFD100950926211B5B53E4201C79B860A89'
    }
}

function Get-ReturnRuntime([string]$Commit) {
    $runtime = & node "$PSScriptRoot/Crowd.cjs" runtime $Commit
    if ($LASTEXITCODE) { throw 'Candidate differs from the pinned crowd experiment' }
    return ($runtime | ConvertFrom-Json -AsHashtable)
}

function Get-ReturnTarget([string]$Against, [string]$Commit, [string]$Shipping, [string]$Selection, [bool]$Fast) {
    if (!$archives.ContainsKey($Against)) { throw 'Unknown baseline' }
    if ($Commit -cnotmatch '^[a-f0-9]{40}$' -or $Shipping -cnotmatch '^[A-F0-9]{64}$') {
        throw 'Supply both the exact candidate commit and Shipping SHA-256'
    }
    if ($Shipping -in $archives.Values.shipping) { throw 'Candidate matches an earlier archive' }
    return [ordered]@{
        baseline=$Against
        cells=$Selection
        tenOnly=$Fast
        sourceReader=(Get-FileHash -LiteralPath "$PSScriptRoot/Candidate.cjs").Hash
        commit=$Commit
        shipping=$Shipping
        runtime=Get-ReturnRuntime $Commit
        runner=(Get-FileHash -LiteralPath "$PSScriptRoot/RunCrowd.ps1").Hash
        crowd=(Get-FileHash -LiteralPath "$PSScriptRoot/Crowd.cjs").Hash
        verifier=(Get-FileHash -LiteralPath "$PSScriptRoot/Repair.cjs").Hash
    }
}

function Get-TargetReleases($Target) {
    return [ordered]@{
        A=$archives[$Target.baseline]
        B=@{revision=$Target.commit; shipping=$Target.shipping}
    }
}

function New-TargetSession {
    $selected = if ($Baseline -eq '12.9') { $Cells } else { '' }
    $target = Get-ReturnTarget $Baseline $CandidateCommit.ToLowerInvariant() $CandidateSHA256.ToUpperInvariant() $selected $TenOnly.IsPresent
    $releases = Get-TargetReleases $target
    # The existing session code hashes both packages against these exact arms.
    New-ReturnSession
    $file = "$out/Seal.json"
    $record = Confirm-ReturnSession
    $record.repair = $target
    $record | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath $file
    (Get-FileHash -LiteralPath $file).Hash | Set-Content -LiteralPath "$out/Seal.sha256"
}

function Confirm-TargetSession([switch]$Launch) {
    $record = Confirm-ReturnSession
    if (!$record.repair) { throw 'Missing renderer repair seal' }
    $target = Get-ReturnTarget $record.repair.baseline $record.repair.commit $record.repair.shipping $record.repair.cells $record.repair.tenOnly
    if (($target | ConvertTo-Json -Depth 8 -Compress) -cne ($record.repair | ConvertTo-Json -Depth 8 -Compress)) {
        throw 'Changed candidate, comparison or verifier'
    }
    $releases = Get-TargetReleases $target
    foreach ($arm in 'A','B') {
        $package = $record.packages[$arm]
        if ($package.revision -cne $releases[$arm].revision -or $package.shipping -cne $releases[$arm].shipping) {
            throw "Unmatched commit or Shipping hash for $arm"
        }
    }
    if ($Launch) { Confirm-ReturnSession -Launch | Out-Null }
    return $record
}

function Update-TargetReport {
    & node "$PSScriptRoot/Repair.cjs" report $out
    if ($LASTEXITCODE) { throw 'Inspect the sealed comparison and retained attempts' }
}

function Get-CrowdCells([string]$Selection) {
    if (!$Selection) {
        $Selection = & node "$PSScriptRoot/Crowd.cjs" cells
        if ($LASTEXITCODE) { throw 'Cannot enumerate the 1x cells' }
    }
    $chosen = $Selection.Split(',')
    if (($chosen -notmatch '-1$') -or '' -in $chosen -or @($chosen | Sort-Object -Unique).Count -ne $chosen.Count) {
        throw 'Direct crowd comparisons require distinct 1x cells'
    }
    return $Selection
}

if ($Phase -eq 'Check') {
    & node "$PSScriptRoot/Crowd.cjs" check
    if ($LASTEXITCODE) { throw 'Crowd pin checks failed' }
    if ((Get-CrowdCells '').Split(',').Count -ne 16) { throw 'Expected 16 direct cells' }
    if ((Get-CrowdCells '112-91638-1') -ne '112-91638-1') { throw 'Wrong direct selection' }
    foreach ($invalid in '112-91638-10','3-91638-1,3-91638-1') {
        try {
            Get-CrowdCells $invalid | Out-Null
            throw 'Invalid direct selection accepted'
        } catch {
            if ($_.Exception.Message -notlike 'Direct crowd comparisons*') { throw }
        }
    }
    . "$PSScriptRoot/CheckRepair.ps1"
    return
}
if (!$Tag) { throw 'Supply -Tag' }
$out = "$base/$Tag"
if ($Priority -and $Cells) { throw 'Choose -Priority or -Cells' }
if ($Phase -eq 'Batch' -and ($Round -or $Repeat)) { throw 'Use Measure for individual rounds and repeats' }
if ($Phase -eq 'Prepare') {
    if (!$CandidateCommit -or !$CandidateSHA256) { throw 'Supply -CandidateCommit and -CandidateSHA256 together' }
    if (!$Prior -or !$Candidate -or !$Taste -or !$Operator) {
        throw 'Supply -Prior, -Candidate, -Taste and a local -Operator alias'
    }
    if (!$Baseline) { $Baseline = '12.9' }
    if ($Baseline -eq '12.9') {
        $Cells = Get-CrowdCells $Cells
    } elseif ($Cells) { throw 'Only the direct comparison takes -Cells during Prepare' }
} elseif ($Prior -or $Candidate -or $CandidateCommit -or $CandidateSHA256 -or $Taste -or $Operator -or $Baseline) {
    throw 'Only Prepare takes the baseline, candidate identity, archives, native input and operator'
}

$mutex = [Threading.Mutex]::new($false, 'Local\LumenlifePerformance107')
$acquired = $false
try {
    $acquired = $mutex.WaitOne(0)
    if (!$acquired) { throw 'Another performance review owns the slot' }
    if ($Phase -eq 'Prepare') {
        if (Test-Path -LiteralPath $out) { throw 'Choose a fresh tag' }
        Wait-DeliverySlot
        New-TargetSession
    }
    $measure = $Phase -in 'Measure','Batch'
    $seal = Confirm-TargetSession -Launch:$measure
    if ($measure) {
        if ($Cells) {
            foreach ($cell in $Cells.Split(',')) {
                if (($seal.repair.baseline -eq '12.8' -and !$cell.EndsWith('-1')) -or
                    ($seal.repair.baseline -eq '12.9' -and $cell -notin $seal.repair.cells.Split(','))) {
                    throw "Outside the sealed repair selection $cell"
                }
            }
        }
    }
    if ($Phase -in 'Noise','Recover') {
        if (!$Pair -or !$Reason.Trim()) { throw 'Supply -Pair and an external reason' }
        $action = if ($Phase -eq 'Noise') { 'noise' } else { 'close' }
        Invoke-ReturnReport $action $Pair $Reason
    }
    Update-TargetReport
    if ($measure) {
        Wait-DeliverySlot
        try {
            if (!$Repeat) { Invoke-ReturnPass 1 }
            if ($Phase -eq 'Batch') { Update-TargetReport }
            if ($Repeat -or $Phase -eq 'Batch') { Invoke-ReturnPass 2 }
        } finally {
            Confirm-TargetSession -Launch | Out-Null
            Update-TargetReport
        }
    }
} finally {
    if ($acquired) { $mutex.ReleaseMutex() }
    $mutex.Dispose()
}
