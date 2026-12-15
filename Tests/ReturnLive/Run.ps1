#requires -Version 7.4
# Check and Prepare perform only CPU functional checks. Only Build invokes
# UBT and only Live launches games. Use a fresh short tag for a new export.
[CmdletBinding()]
param(
    [ValidateSet('Check','Prepare','Audit','Build','Live','Replay','Report')][string]$Phase = 'Check',
    [Parameter(Mandatory)][ValidatePattern('^[A-Za-z0-9_-]{1,24}$')][string]$Tag,
    [ValidatePattern('^[0-9a-fA-F]{7,40}$')][string]$CandidateCommit,
    [ValidatePattern('^[0-9a-fA-F]{64}$')][string]$CandidateSHA256,
    [string]$Windows,
    [string]$Prior,
    [string]$Engine = (Join-Path $env:ProgramFiles 'Epic Games/UE_5.8')
)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot/../Performance97/Session.ps1"
. "$PSScriptRoot/../Performance100/FramesSession.ps1"
. "$PSScriptRoot/../FormsDelivery/Session.ps1"
. "$PSScriptRoot/../FormsDelivery/Build.ps1"
. "$PSScriptRoot/../FormsDelivery/Measure.ps1"
. "$PSScriptRoot/Prepare.ps1"
. "$PSScriptRoot/Runtime.ps1"
. "$PSScriptRoot/Session.ps1"

$root = (Resolve-Path -LiteralPath "$PSScriptRoot/../..").Path
$out = "$root/Saved/ReturnLive/$Tag"
$report = "$PSScriptRoot/Report.cjs"

if ($Phase -ne 'Prepare' -and ($CandidateSHA256 -or $Windows -or $Prior)) {
    throw 'Specify the archive inputs only during Prepare'
}
if ($Phase -in 'Check','Prepare') {
    $runtime = Get-ReturnRuntime $CandidateCommit
    $release = $runtime.release
    Test-ReturnCode
    if ($Phase -eq 'Prepare') {
        if ([bool]$CandidateCommit -ne [bool]$CandidateSHA256) {
            throw 'Supply both -CandidateCommit and -CandidateSHA256 for a new runtime'
        }
        $candidateHash = if ($CandidateSHA256) { $CandidateSHA256.ToUpperInvariant() } else { $baselineHash }
        Test-ReturnArchive $release $candidateHash
        if (!$Windows -or !$Prior) { throw 'Supply the two reviewed Windows package directories' }
        $head = Get-DeliveryHead $root
        $Windows = (Resolve-Path -LiteralPath $Windows).Path
        $Prior = (Resolve-Path -LiteralPath $Prior).Path
        if ((Get-FileHash -LiteralPath (Get-FrameBinary $Windows)).Hash -cne $candidateHash -or
            (Get-FileHash -LiteralPath (Get-FrameBinary $Prior)).Hash -cne $priorHash) {
            throw 'Candidate or 11.2 inner Shipping hash mismatch'
        }
    }
    New-Item -ItemType Directory -Path $out | Out-Null
    Write-Output "Preparing CPU controls from $release in $out"
    $runtime | ConvertTo-Json -Compress | Set-Content -LiteralPath "$out/Runtime.json"
    & node $report plan > "$out/Plan.json"
    if ($LASTEXITCODE) { throw 'Schedule failed' }
    New-ReturnProbe $out $release
    & node $report fixtures $out
    if ($LASTEXITCODE) { throw 'Fixture parity failed' }
    Test-ReturnControls $out
    if ($Phase -eq 'Check') { return }
    $seal = [ordered]@{
        release = $release
        head = $head
        windows = $Windows
        prior = $Prior
        shipping = $candidateHash
        reference = $priorHash
        cook = Get-DeliveryCook $Windows
        inputs = Get-ReturnInputs $out
    }
    $seal | ConvertTo-Json | Set-Content -LiteralPath "$out/Seal.json"
    Confirm-ReturnSession
    Write-Output "Sealed $Tag at $head. No Unreal build or measurements."
    return
}
if ($CandidateCommit) { throw 'Use the sealed revision after Prepare' }
$seal = Get-Content -LiteralPath "$out/Seal.json" -Raw | ConvertFrom-Json
$runtime = Get-ReturnRuntime $seal.release
$release = $runtime.release
$candidateHash = $seal.shipping
Confirm-ReturnSession
if ($Phase -eq 'Audit') {
    & node $report fixtures $out
    if ($LASTEXITCODE) { throw 'Fixture audit failed' }
    Confirm-ReturnSession
    Write-Output "Verified source, controls, cook and release binaries for $Tag"
    return
}

if ($Phase -ne 'Build') {
    $build = Get-Content -LiteralPath "$out/Build.json" -Raw | ConvertFrom-Json
    Confirm-ReturnBuild
}
if ($Phase -eq 'Report') {
    & node $report report $out
    if ($LASTEXITCODE) { throw 'Review all attempts and delivery misses' }
    return
}
$mutex = [Threading.Mutex]::new($false, 'Local\LumenlifePerformance107')
if (!$mutex.WaitOne(0)) {
    $mutex.Dispose()
    throw 'A performance review is already in progress'
}
try {
    Wait-DeliverySlot
    if ($Phase -eq 'Build') {
        if (Test-Path -LiteralPath "$out/Probe/Windows") { throw 'Use a new tag for another build' }
        Build-DeliveryShipping $Engine "$out/Probe" $seal.windows
        $binary = Get-FrameBinary "$out/Probe/Windows"
        $build = [ordered]@{
            shipping = (Get-FileHash -LiteralPath $binary).Hash
            release = $release
            original = $candidateHash
            seal = (Get-FileHash -LiteralPath "$out/Seal.json").Hash
        }
        Confirm-ReturnBuild
        $build | ConvertTo-Json | Set-Content -LiteralPath "$out/Build.json"
        Write-Output "Diagnostic Shipping SHA-256 $($build.shipping)"
    } elseif ($Phase -eq 'Live') {
        Invoke-ReturnWindows
        Write-Output 'Launches ended. Run Replay before interpreting the receipts.'
    } else {
        New-ReturnReplays
        & node $report report $out
        if ($LASTEXITCODE) { throw 'Inspect raw evidence and any delivery misses' }
    }
} finally {
    $mutex.ReleaseMutex()
    $mutex.Dispose()
    Confirm-ReturnSession
    if ($build) { Confirm-ReturnBuild }
}
