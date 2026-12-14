#requires -Version 7.4
[CmdletBinding()]
param(
    [ValidateSet('Check','Prepare','Measure','Batch','Report','Recover','Noise')][string]$Phase='Check',
    [ValidatePattern('^[A-Za-z0-9_-]{1,40}$')][string]$Tag,
    [ValidateSet('11.2','12.8')][string]$Baseline,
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
$base = "$root/Saved/ReturnFrames"
$archives = @{'11.2'=$releases.A; '12.8'=$releases.B}

function Get-ReturnRuntime([string]$Commit) {
    $runtime = & node "$PSScriptRoot/Candidate.cjs" runtime $Commit
    if ($LASTEXITCODE) { throw 'Candidate differs from the permitted 12.8 runtime changes' }
    return ($runtime | ConvertFrom-Json -AsHashtable)
}

function Get-ReturnTarget([string]$Against, [string]$Commit, [string]$Shipping) {
    if (!$archives.ContainsKey($Against)) { throw 'Unknown baseline' }
    if ($Commit -cnotmatch '^[a-f0-9]{40}$' -or $Shipping -cnotmatch '^[A-F0-9]{64}$') {
        throw 'Supply both the exact candidate commit and Shipping SHA-256'
    }
    if ($Shipping -in $archives.Values.shipping) { throw 'Candidate matches an earlier archive' }
    return [ordered]@{
        baseline=$Against
        commit=$Commit
        shipping=$Shipping
        runtime=Get-ReturnRuntime $Commit
        runner=(Get-FileHash -LiteralPath "$PSScriptRoot/Run129.ps1").Hash
        verifier=(Get-FileHash -LiteralPath "$PSScriptRoot/Candidate.cjs").Hash
    }
}

function Get-TargetReleases($Target) {
    return [ordered]@{
        A=$archives[$Target.baseline]
        B=@{revision=$Target.commit; shipping=$Target.shipping}
    }
}

function New-TargetSession {
    $target = Get-ReturnTarget $Baseline $CandidateCommit.ToLowerInvariant() $CandidateSHA256.ToUpperInvariant()
    $releases = Get-TargetReleases $target
    # The existing session code hashes both packages against these exact arms.
    New-ReturnSession
    $file = "$out/Seal.json"
    $record = Confirm-ReturnSession
    $record.target = $target
    $record | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath $file
    (Get-FileHash -LiteralPath $file).Hash | Set-Content -LiteralPath "$out/Seal.sha256"
}

function Confirm-TargetSession([switch]$Launch) {
    $record = Confirm-ReturnSession
    if (!$record.target) { throw 'Use Run.ps1 for earlier archive comparisons' }
    $target = Get-ReturnTarget $record.target.baseline $record.target.commit $record.target.shipping
    if (($target | ConvertTo-Json -Depth 8 -Compress) -cne ($record.target | ConvertTo-Json -Depth 8 -Compress)) {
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
    & node "$PSScriptRoot/Candidate.cjs" report $out
    if ($LASTEXITCODE) { throw 'Inspect the sealed comparison and retained attempts' }
}

if ($Phase -eq 'Check') {
    & "$PSScriptRoot/Run.ps1" -Phase Check
    . "$PSScriptRoot/Check129.ps1"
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
    if (!$Baseline) { $Baseline = '11.2' }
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
    if ($seal.target.baseline -eq '12.8' -and $Cells -and ($Cells.Split(',') -notmatch '-1$')) {
        throw 'The 12.8 control only covers 1x'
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
