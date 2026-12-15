# PowerShell 7. Only Measure launches Shipping. See README.md for the
# observer-only Quick subset and the previous-release SHA-256 argument.
[CmdletBinding()]
param(
    [switch]$Check,
    [ValidateSet('Seal','Measure','Report')][string]$Stage,
    [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Tag,
    [string]$Windows,[Alias('Reference')][string]$Baseline,
    [ValidatePattern('^[0-9a-fA-F]{64}$')][string]$ReferenceSHA256,
    [switch]$Quick
)
$ErrorActionPreference='Stop'
. "$PSScriptRoot/Gate.ps1"
$root=(Resolve-Path "$PSScriptRoot/../..").Path
if($Check){
    if($Stage){throw 'Use -Check alone'}
    & "$PSScriptRoot/Check.ps1"
    return
}
if(!$Stage -or !$Tag){throw 'Use -Check or supply -Stage and -Tag'}
$out="$root/Saved/Performance102/$Tag"
$inputs=@{}
foreach($file in 'Run.ps1','Gate.ps1','../Performance101/Frames.ps1','../Performance100/FramesData.ps1',
    '../Performance100/FramesSession.ps1','../../Notes/Data/10.0/Performance/Endpoints.csv','../../Notes/Data/10.1/Performance/Frames.csv'){
    $inputs[$file]=(Get-FileHash -LiteralPath "$PSScriptRoot/$file").Hash
}
function Get-CandidateHead {
    $sha=git -C $root rev-parse --verify HEAD
    if($LASTEXITCODE){throw 'Cannot identify candidate HEAD'}
    $changes=git -C $root status --porcelain -- LumenCore Config Content Source Lumenlife.uproject Tests/Performance102
    if($LASTEXITCODE -or $changes){throw 'Candidate game or gate differs from HEAD'}
    $sha
}
function Confirm-GatePackages($Seal){
    if((Get-CandidateHead) -ne $Seal.head){throw 'Candidate HEAD changed'}
    foreach($name in 'Reference','Candidate'){
        if((Get-FileHash -LiteralPath $Seal.paths[$name]).Hash -ne $Seal.hashes[$name]){throw "$name package changed"}
    }
}
if($Stage -eq 'Seal'){
    if(!$Windows -or !$Baseline -or !$ReferenceSHA256){throw 'Seal requires -Windows, -Baseline and -ReferenceSHA256'}
    $head=Get-CandidateHead
    $paths=@{Reference=Get-FrameBinary $Baseline;Candidate=Get-FrameBinary $Windows}
    $hashes=@{}
    foreach($name in $paths.Keys){$hashes[$name]=(Get-FileHash -LiteralPath $paths[$name]).Hash}
    if($hashes.Reference -ne $ReferenceSHA256 -or $hashes.Candidate -eq $hashes.Reference){throw 'Wrong reference SHA or identical builds'}
    $null=Get-GateEndpoints
    $plan=@(Get-GatePlan $Quick)
    New-Item -ItemType Directory -Path $out | Out-Null
    $plan | Export-Csv "$out/Plan.csv" -UseQuotes AsNeeded
    [ordered]@{head=$head;quick=[bool]$Quick;paths=$paths;hashes=$hashes;inputs=$inputs;
               plan=(Get-FileHash "$out/Plan.csv").Hash} | ConvertTo-Json -Depth 4 | Set-Content "$out/Seal.json"
    Write-Output "Sealed $head against $ReferenceSHA256 for $($plan.Count) launches"
    return
}
$seal=Get-Content "$out/Seal.json" -Raw | ConvertFrom-Json -AsHashtable
foreach($file in $inputs.Keys){if($inputs[$file] -ne $seal.inputs[$file]){throw "Sealed input changed $file"}}
if($ReferenceSHA256 -and $ReferenceSHA256 -ne $seal.hashes.Reference){throw 'Reference SHA differs from seal'}
if(($Quick -and !$seal.quick) -or (Get-FileHash "$out/Plan.csv").Hash -ne $seal.plan){throw 'Sealed schedule changed'}
$plan=@(Get-GatePlan $seal.quick)
if(($plan | ConvertTo-Csv -UseQuotes AsNeeded) -join "`n" -cne ((Get-Content "$out/Plan.csv") -join "`n")){
    throw 'Plan differs from sealed schedule'
}
$dirs="$out/Trials"
if($Stage -eq 'Measure'){
    Confirm-GatePackages $seal
    New-Item -ItemType Directory -Path $dirs | Out-Null
    try {Invoke-GatePairs $plan $dirs $seal -Measure}
    finally {Confirm-GatePackages $seal}
}else{
    Invoke-GatePairs $plan $dirs $seal
}
