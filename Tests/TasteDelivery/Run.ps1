#requires -Version 7.4
[CmdletBinding()]
param(
    [ValidateSet('Check','Prepare','Endpoints','Seal','LiveBuild','Frames','Live','Report')][string]$Phase='Check',
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag,
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$NativeTag,
    [string]$Windows,
    [ValidatePattern('^[0-9a-fA-F]{64}$')][string]$ShippingSHA256,
    [string]$Engine='C:/Program Files/Epic Games/UE_5.8'
)
$ErrorActionPreference='Stop'
. "$PSScriptRoot/../Performance97/Session.ps1"
. "$PSScriptRoot/../Performance100/FramesSession.ps1"
. "$PSScriptRoot/../FormsDelivery/Session.ps1"
. "$PSScriptRoot/../FormsDelivery/Build.ps1"
. "$PSScriptRoot/../FormsDelivery/Measure.ps1"
. "$PSScriptRoot/Native.ps1"
. "$PSScriptRoot/Session.ps1"
$root=(Resolve-Path -LiteralPath "$PSScriptRoot/../..").Path
$base="$root/Saved/TasteDelivery"
if($Phase -eq 'Check'){
    $head=git -C $root rev-parse --verify HEAD
    if($LASTEXITCODE){throw 'Cannot identify native controls'}
    $check=(New-Item -ItemType Directory -Path "$base/Check-$([guid]::NewGuid().ToString('N').Substring(0,10))").FullName
    Write-Host "Untimed controls $head in $check"
    & node "$PSScriptRoot/Check.cjs" "$check/Fixture"
    if($LASTEXITCODE){throw 'Synthetic checks failed'}
    New-TasteProbe $head "$check/Probe"
    New-TasteReader "$check/Reader" $head
    Invoke-TasteReference "$check/Reader" -Smoke
    foreach($name in 'SmokeOpenings.csv','SmokeEndpoints.csv','SmokeLive.csv'){
        $expected=Get-Content -LiteralPath "$root/Notes/Data/11.2/Delivery/Smoke/$name" -Raw
        $actual=Get-Content -LiteralPath "$check/Reader/$name" -Raw
        if($actual.Replace("`r`n","`n") -cne $expected.Replace("`r`n","`n")){throw "Smoke change in $name"}
    }
    Write-Host 'PASS untimed checks. No game build or launch.'
    return
}
if(!$Tag){throw 'Supply -Tag'}
if($Phase -in 'Prepare','Endpoints'){
    $folder="$base/Readers/$Tag"
    if($Phase -eq 'Prepare'){
        $head=Get-DeliveryHead $root
        if(Test-Path -LiteralPath $folder){throw 'Choose a fresh reader tag'}
        New-TasteReader $folder $head
        Get-TasteReaderSeal $folder | Set-Content -LiteralPath "$folder/Reader.json" -Encoding utf8
        Invoke-TasteReference $folder -Smoke
        Confirm-TasteReader $folder
    }else{
        Confirm-TasteReader $folder
        & node "$PSScriptRoot/Reference.cjs" smoke $folder
        if($LASTEXITCODE){throw 'Reader smoke inputs changed'}
        Invoke-TasteReference $folder
        Confirm-TasteEndpoints $folder
    }
    return
}
$out="$base/$Tag"
if($Phase -eq 'Seal'){
    if(!$Windows){throw 'Supply -Windows pointing at the packaged Windows folder'}
    if(!$NativeTag){$NativeTag=$Tag}
    if(Test-Path -LiteralPath $out){throw 'Choose a fresh delivery tag'}
    New-TasteSession $out (Resolve-Path -LiteralPath $Windows).Path $NativeTag $ShippingSHA256
    return
}
$seal=Get-Content -LiteralPath "$out/Seal.json" -Raw | ConvertFrom-Json -AsHashtable
Confirm-TasteInputs $out $seal
if(($NativeTag -and $NativeTag -ne $seal.nativeTag) -or
   ($Windows -and (Resolve-Path -LiteralPath $Windows).Path -ne $seal.windows) -or
   ($ShippingSHA256 -and $ShippingSHA256 -ne $seal.shipping)){throw 'Request differs from sealed session'}
if($Phase -eq 'Report'){
    & node "$PSScriptRoot/Report.cjs" report $out
    if($LASTEXITCODE){throw 'Inspect the retained report and threshold results'}
    return
}

# Only LiveBuild compiles the diagnostic game. Only Frames and Live
# launch, one at a time under the existing performance review mutex.
$mutex=[Threading.Mutex]::new($false,'Local\LumenlifePerformance107')
if(!$mutex.WaitOne(0)){$mutex.Dispose();throw 'Another native review owns the slot'}
try {
    Confirm-TasteSession $out $seal
    Wait-DeliverySlot
    $scratch="$out/Probe"
    if($Phase -eq 'LiveBuild'){
        New-TasteProbe $seal.head $scratch
        Build-DeliveryShipping $Engine $scratch $seal.windows
        $digest=(Get-FileHash -LiteralPath (Get-FrameBinary "$scratch/Windows")).Hash
        if($digest -eq $seal.shipping){throw 'Diagnostic matches production executable'}
        Test-DeliveryPackage "$scratch/Windows" $digest $seal.cook
        Confirm-TasteSession $out $seal
        [ordered]@{head=$seal.head;shipping=$digest;original=$seal.shipping;cook=$seal.cook;
            tools=Get-Content -LiteralPath "$scratch/Toolchain.json" -Raw | ConvertFrom-Json} |
            ConvertTo-Json -Depth 4 | Set-Content -LiteralPath "$out/Probe.json" -Encoding utf8
        Write-Host "Prepared live diagnostic $digest"
        return
    }
    $package=$seal.windows
    $digest=$seal.shipping
    if($Phase -eq 'Live'){
        $probe=Get-Content -LiteralPath "$out/Probe.json" -Raw | ConvertFrom-Json
        if($probe.head -ne $seal.head -or $probe.original -ne $seal.shipping -or $probe.cook -ne $seal.cook -or
           $probe.shipping -eq $seal.shipping){throw 'Diagnostic identity differs from seal'}
        $package="$scratch/Windows"
        $digest=$probe.shipping
        Test-DeliveryPackage $package $digest $seal.cook
    }
    try {
        Invoke-TasteSchedule $Phase $out (Get-FrameBinary $package) $digest
        if($Phase -eq 'Live'){New-TasteReplays $out $seal}
    } finally {
        Confirm-TasteSession $out $seal
        if($Phase -eq 'Live'){Test-DeliveryPackage $package $digest $seal.cook}
    }
    & node "$PSScriptRoot/Report.cjs" ($Phase.ToLowerInvariant()) $out
    if($LASTEXITCODE){throw "Inspect $Phase results in Saved/TasteDelivery/$Tag"}
} finally {
    $mutex.ReleaseMutex()
    $mutex.Dispose()
}
