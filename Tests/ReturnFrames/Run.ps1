#requires -Version 7.4
[CmdletBinding()]
param(
    [ValidateSet('Check','Prepare','Measure','Batch','Report','Recover','Noise')][string]$Phase='Check',
    [ValidatePattern('^[A-Za-z0-9_-]{1,40}$')][string]$Tag,
    [string]$Prior,
    [string]$Candidate,
    [string]$Equivalent,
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

if ($Phase -eq 'Check') {
    $out = (New-Item -ItemType Directory -Path "$base/Check-$([guid]::NewGuid().ToString('N').Substring(0,10))").FullName
    Write-Host "Static and synthetic controls in $out"
    & node "$PSScriptRoot/Check.cjs" $out
    if ($LASTEXITCODE) { throw 'Synthetic frame checks failed' }
    . "$PSScriptRoot/Check.ps1"
    return
}
if (!$Tag) { throw 'Supply -Tag' }
$out = "$base/$Tag"
if ($Priority -and $Cells) { throw 'Choose -Priority or -Cells' }
if ($Equivalent -and $Phase -ne 'Report') { throw 'Use Report to check a later archive' }
if ($Phase -eq 'Batch' -and ($Round -or $Repeat)) { throw 'Use Measure for individual rounds and repeats' }
if ($Phase -ne 'Prepare' -and ($Prior -or $Candidate -or $Taste -or $Operator)) {
    throw 'Only Prepare takes archive, native input and operator arguments'
}

$mutex = [Threading.Mutex]::new($false, 'Local\LumenlifePerformance107')
$acquired = $false
try {
    $acquired = $mutex.WaitOne(0)
    if (!$acquired) { throw 'Another performance review owns the slot' }
    if ($Phase -eq 'Prepare') {
        if (!$Prior -or !$Candidate -or !$Taste -or !$Operator) {
            throw 'Supply -Prior, -Candidate, -Taste and a local -Operator alias'
        }
        if (Test-Path -LiteralPath $out) { throw 'Choose a fresh tag' }
        Wait-DeliverySlot
        New-ReturnSession
    }
    $measure = $Phase -in 'Measure','Batch'
    $seal = Confirm-ReturnSession -Launch:$measure
    if ($Phase -in 'Noise','Recover') {
        if (!$Pair -or !$Reason.Trim()) { throw 'Supply -Pair and an external reason' }
        $action = if ($Phase -eq 'Noise') { 'noise' } else { 'close' }
        Invoke-ReturnReport $action $Pair $Reason
    }
    Invoke-ReturnReport report
    if ($Equivalent) {
        $windows = (Resolve-Path -LiteralPath $Equivalent).Path
        $package = $seal.packages.B
        Test-DeliveryPackage $windows $package.shipping $package.cook
        [ordered]@{
            windows=$windows
            shipping=$package.shipping
            cook=$package.cook
            comparedWith=$package.revision
            seal=(Get-FileHash -LiteralPath "$out/Seal.json").Hash
            utc=[DateTime]::UtcNow.ToString('o')
        } | ConvertTo-Json | Set-Content -LiteralPath "$out/Equivalent-$([guid]::NewGuid().ToString('N')).json"
        Write-Host 'Later archive matches the measured Shipping executable and cook.'
    }
    if ($measure) {
        Wait-DeliverySlot
        try {
            if (!$Repeat) { Invoke-ReturnPass 1 }
            if ($Phase -eq 'Batch') { Invoke-ReturnReport report }
            if ($Repeat -or $Phase -eq 'Batch') { Invoke-ReturnPass 2 }
        } finally {
            Confirm-ReturnSession -Launch | Out-Null
            Invoke-ReturnReport report
        }
    }
} finally {
    if ($acquired) { $mutex.ReleaseMutex() }
    $mutex.Dispose()
}
