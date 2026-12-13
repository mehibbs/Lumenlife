# Windows Shipping comparisons. -PlanOnly never builds, launches or writes.
# -Smoke selects the three priority windows. Filter further with -Comparison,
# -Scenes and -Speeds. -ReportOnly rechecks raw files using the saved plan.
[CmdletBinding(DefaultParameterSetName='Capture')]
param(
    [Parameter(Mandatory,ParameterSetName='Capture')][string]$Windows,
    [Parameter(ParameterSetName='Capture')][string]$Baseline,
    [Parameter(Mandatory,ParameterSetName='Plan')][switch]$PlanOnly,
    [Parameter(Mandatory,ParameterSetName='Report')][switch]$ReportOnly,
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag='Frames',
    [ValidateRange(1,16)][int]$Rounds=4,
    [ValidateSet('Ordinary','Social','Working')][string[]]$Comparison=@('Ordinary','Social','Working'),
    [ValidateSet('Quiet','Busy')][string[]]$Scenes=@('Quiet','Busy'),
    [ValidateSet('0.25','1','3','10')][string[]]$Speeds=@('0.25','1','3','10'),
    [switch]$Smoke
)
$ErrorActionPreference='Stop'
. "$PSScriptRoot/FramesData.ps1"
. "$PSScriptRoot/FramesSession.ps1"
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$out="$root/Saved/Performance100/$Tag"
if($Smoke -and !$PSBoundParameters.ContainsKey('Rounds')){$Rounds=1}
$config=[pscustomobject]@{
    rounds=$Rounds;comparison=$Comparison;scenes=$Scenes;speeds=$Speeds;smoke=[bool]$Smoke
}
if($ReportOnly){
    $saved=Get-Content -LiteralPath "$out/Session.json" -Raw | ConvertFrom-Json -AsHashtable
    $config=$saved.plan
}
$plan=@(Get-FramePlan $config)
if(!$plan.Count){throw 'No matching frame comparisons'}
if($PlanOnly){return $plan}

$binaries=@{}
if($ReportOnly){
    $digests=$saved.digests
    if((Get-FileHash -LiteralPath "$out/Endpoints.csv").Hash -ne $saved.endpoints){throw 'Endpoint table changed'}
}else{
    if(Test-Path -LiteralPath $out){throw "Use a fresh -Tag or -ReportOnly for $out"}
    if(!$Baseline){$Baseline="$root/Saved/FirstNeighbours96/Windows"}
    $binaries.Reference=Get-FrameBinary $Baseline
    $binaries.Candidate=Get-FrameBinary $Windows
    $digests=@{}
    foreach($name in $binaries.Keys){$digests[$name]=(Get-FileHash -LiteralPath $binaries[$name]).Hash}
}
if($digests.Reference -ne $reference96){throw 'Expected the preserved 9.6 Shipping executable'}
if($digests.Candidate -notmatch '^[0-9a-f]{64}$' -or $digests.Candidate -eq $reference96){
    throw 'Expected a distinct 10.0 Shipping executable'
}
if(!$ReportOnly){
    Wait-FrameSlot
    New-Item -ItemType Directory -Path $out | Out-Null
    New-FrameEndpoints $out
    [ordered]@{
        plan=$config;digests=$digests;endpoints=(Get-FileHash -LiteralPath "$out/Endpoints.csv").Hash
    } | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath "$out/Session.json"
}
$endpoints=Get-FrameEndpoints (Import-Csv -LiteralPath "$out/Endpoints.csv")
Invoke-FrameMatrix $plan $out $binaries $digests $endpoints -ReportOnly:$ReportOnly
foreach($name in $binaries.Keys){
    if((Get-FileHash -LiteralPath $binaries[$name]).Hash -ne $digests[$name]){throw "$name executable changed"}
}
Write-Host "Fixed-step results $out"
