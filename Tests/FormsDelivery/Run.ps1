#requires -Version 7.4
[CmdletBinding()]
param(
    [ValidateSet('Check','Seal','Frames','LiveBuild','Live','Report')][string]$Phase='Check',
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag,
    [string]$CandidateRoot,
    [string]$Windows,
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$NativeTag,
    [ValidatePattern('^[0-9a-fA-F]{64}$')][string]$ShippingSHA256,
    [string]$Engine='C:/Program Files/Epic Games/UE_5.8'
)
$ErrorActionPreference='Stop'
. "$PSScriptRoot/../Performance97/Session.ps1"
. "$PSScriptRoot/../Performance100/FramesSession.ps1"
. "$PSScriptRoot/Session.ps1"
. "$PSScriptRoot/Build.ps1"
. "$PSScriptRoot/Measure.ps1"
$homeRoot=(Resolve-Path -LiteralPath "$PSScriptRoot/../..").Path
$base="$homeRoot/Saved/FormsDelivery"
if($CandidateRoot){$CandidateRoot=(Resolve-Path -LiteralPath $CandidateRoot).Path}
if($Phase -eq 'Check'){
    if(!$CandidateRoot){$CandidateRoot=$homeRoot}
    $head=git -C $CandidateRoot rev-parse --verify HEAD
    if($LASTEXITCODE){throw 'Missing native control revision'}
    $check=(New-Item -ItemType Directory -Path "$base/Check-$([guid]::NewGuid().ToString('N').Substring(0,12))").FullName
    & node "$PSScriptRoot/Check.cjs" "$check/Fixture"
    if($LASTEXITCODE){throw 'Synthetic report checks failed'}
    New-DeliverySource $CandidateRoot $head "$check/Probe"
    Build-DeliveryCounters $CandidateRoot "$check/Probe"
    Write-Host "PASS untimed controls on $head. No game build or launch."
    return
}
if(!$Tag){throw 'Supply -Tag'}
$out="$base/$Tag"
if($Phase -eq 'Seal'){
    if(!$Windows -or !$NativeTag){throw 'Seal requires -Windows and -NativeTag'}
    if(!$CandidateRoot){$CandidateRoot=$homeRoot}
    if(Test-Path -LiteralPath $out){throw 'Use a new delivery tag'}
    New-DeliverySession $out $CandidateRoot (Resolve-Path -LiteralPath $Windows).Path $NativeTag $ShippingSHA256
    return
}
$seal=Get-Content -LiteralPath "$out/Seal.json" -Raw | ConvertFrom-Json -AsHashtable
Test-DeliveryInputs $out $seal
if(($CandidateRoot -and $CandidateRoot -ne $seal.candidate) -or ($NativeTag -and $NativeTag -ne $seal.nativeTag) -or
   ($Windows -and (Resolve-Path -LiteralPath $Windows).Path -ne $seal.windows) -or
   ($ShippingSHA256 -and $ShippingSHA256 -ne $seal.shipping)){throw 'Request differs from sealed session'}
if($Phase -eq 'Report'){
    & node "$PSScriptRoot/Report.cjs" report $out
    if($LASTEXITCODE){throw 'Check the report and retained trial evidence'}
    return
}

# Share the native review mutex. The idle monitor also checks jobs outside
# this lock. No native replay or temporary Shipping build runs beside a game.
$mutex=[Threading.Mutex]::new($false,'Local\LumenlifePerformance107')
if(!$mutex.WaitOne(0)){$mutex.Dispose();throw 'Another native review owns the slot'}
try {
    Test-DeliverySession $out $seal
    Wait-DeliverySlot
    $scratch="$out/Probe"
    if($Phase -eq 'LiveBuild'){
        New-DeliverySource $seal.candidate $seal.head $scratch
        Build-DeliveryCounters $seal.candidate $scratch
        Build-DeliveryShipping $Engine $scratch $seal.windows
        $exe=Get-FrameBinary "$scratch/Windows"
        $digest=(Get-FileHash -LiteralPath $exe).Hash
        if($digest -eq $seal.shipping){throw 'Diagnostic binary matches original'}
        Test-DeliveryPackage "$scratch/Windows" $digest $seal.cook
        Test-DeliverySession $out $seal
        [ordered]@{head=$seal.head;shipping=$digest;original=$seal.shipping;cook=$seal.cook;
            tools=Get-Content -LiteralPath "$scratch/Toolchain.json" -Raw | ConvertFrom-Json} |
            ConvertTo-Json -Depth 4 | Set-Content -LiteralPath "$out/Probe.json" -Encoding utf8
        Write-Host "Prepared separate live diagnostic $digest"
        return
    }
    if($Phase -eq 'Live'){
        $probe=Get-Content -LiteralPath "$out/Probe.json" -Raw | ConvertFrom-Json
        if($probe.head -ne $seal.head -or $probe.original -ne $seal.shipping -or $probe.cook -ne $seal.cook -or
           $probe.shipping -eq $seal.shipping){throw 'Diagnostic identity differs from seal'}
        $windowsForRun="$scratch/Windows"
        $digest=$probe.shipping
        Test-DeliveryPackage $windowsForRun $digest $seal.cook
    }else{
        $windowsForRun=$seal.windows
        $digest=$seal.shipping
    }
    try {
        Invoke-DeliverySchedule $Phase $out (Get-FrameBinary $windowsForRun) $digest
        if($Phase -eq 'Live'){New-DeliveryReplays $out $seal}
    } finally {
        Test-DeliverySession $out $seal
        if($Phase -eq 'Live'){Test-DeliveryPackage $windowsForRun $digest $seal.cook}
    }
    & node "$PSScriptRoot/Report.cjs" ($Phase.ToLowerInvariant()) $out
    if($LASTEXITCODE){throw "Inspect $Phase results in Saved/FormsDelivery/$Tag"}
} finally {
    $mutex.ReleaseMutex()
    $mutex.Dispose()
}
