# Preserve the 10.0 schedule. Add the body comparison after the three
# existing arms at each speed. No development or player settings are used.
[CmdletBinding(DefaultParameterSetName='Run')]
param(
    [Parameter(Mandatory,ParameterSetName='Run')][string]$Windows,
    [Parameter(Mandatory,ParameterSetName='Run')][string]$Baseline,
    [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Tag='Shore',
    [switch]$FollowUp,
    [ValidateRange(1,4)][int]$RepeatRound,
    [Parameter(Mandatory,ParameterSetName='Plan')][switch]$PlanOnly,
    [Parameter(Mandatory,ParameterSetName='Report')][switch]$ReportOnly,
    [Parameter(Mandatory,ParameterSetName='Endpoints')][switch]$CheckEndpoints
)
$ErrorActionPreference='Stop'
. "$PSScriptRoot/../Performance101/Frames.ps1"
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$out="$root/Saved/LongShore/$Tag"
$config=@{rounds=4;scenes='Busy','Quiet';speeds='0.25','1','3','10';comparison='Ordinary','Social','Working'}
$plan=@(foreach($r in (Get-FramePlan $config)){
    $r
    if($r.comparison -eq 'Working' -and $r.order -eq 2){
        foreach($order in 1,2){
            $load=$r.PSObject.Copy()
            $load.cell=24+[int]($r.cell/3)
            $load.comparison='Load'
            $load.order=$order
            $load.arm=if($order -eq 1){1-$r.arm}else{$r.arm}
            $load.mode=if($load.arm){'Load'}else{'Working'}
            $load.options=($r.options -replace ' -LumeWorkingShore','')+$(if($load.arm){' -LumeLoad'}else{' -LumeWorkingShore'})
            $load
        }
    }
})
if($plan.Count -ne 256){throw 'Incomplete plan'}
foreach($pair in ($plan | Group-Object round,cell)){
    $a,$b=$pair.Group | Sort-Object arm
    if($pair.Count -ne 2 -or $a.order -eq $b.order -or $a.arm -ne 0 -or $b.arm -ne 1 -or
       $b.mode -ne $b.comparison -or $b.build -ne 'Candidate' -or
       ($a.order -eq 1) -ne (($a.scene -eq 'Quiet') -eq ($a.round%2 -eq 1))){throw 'Pair order'}
    if($a.comparison -eq 'Load' -and ($a.mode -ne 'Working' -or $a.build -ne 'Candidate' -or
       $a.options -notmatch ' -LumeWorkingShore$' -or $b.options -notmatch ' -LumeLoad$')){throw 'Wrong load pair'}
}
# The five mixed cells over 10% in the full run. Repeat each in both
# orders and compare the same resulting population between 10.5 and 10.6.
if($FollowUp){
    $again=@(foreach($r in $plan){
        if($r.cell -notin 6,9,29,30,31){continue}
        $r
        if($r.order -ne 2){continue}
        foreach($order in 1,2){
            $same=$r.PSObject.Copy()
            $same.cell+=40
            $same.order=$order
            $same.arm=if($order -eq 2){1-$r.arm}else{$r.arm}
            $same.build=if($same.arm){'Candidate'}else{'Reference'}
            $same.mode=$r.comparison
            $modeFlag=if($same.mode -eq 'Load'){' -LumeLoad'}else{' -LumeWorkingShore'}
            $same.options=($r.options -replace ' -Lume(Load|WorkingShore)','')+$modeFlag
            $same
        }
    })
    $plan=$again
    if($plan.Count -ne 80){throw 'Incomplete follow-up'}
}
if($RepeatRound){
    if(!$FollowUp){throw 'Repeat only a full follow-up round'}
    $plan=@($plan | Where-Object round -eq $RepeatRound)
    if($plan.Count -ne 20){throw 'Incomplete replacement round'}
}
if($PlanOnly){return $plan}
$bins=@{}
if(!$ReportOnly){
    if(Test-Path -LiteralPath $out){throw 'Use a fresh tag'}
    if(!$CheckEndpoints){Wait-FrameSlot}
    New-Item -ItemType Directory -Path $out | Out-Null
    New-FrameEndpoints $out -Body
}
$map=Get-BodyEndpoints (Import-Csv "$out/Endpoints.csv") $true
if($CheckEndpoints){return}
if($ReportOnly){
    $session=Get-Content -LiteralPath "$out/Session.json" -Raw | ConvertFrom-Json -AsHashtable
    if($session.endpoints -ne (Get-FileHash "$out/Endpoints.csv").Hash){throw 'Changed endpoints'}
    $hashes=$session.digests
}else{
    $bins.Candidate=Get-FrameBinary $Windows
    $bins.Reference=Get-FrameBinary $Baseline
    $hashes=@{}
    foreach($b in $bins.Keys){$hashes[$b]=(Get-FileHash $bins[$b]).Hash}
    @{digests=$hashes;endpoints=(Get-FileHash "$out/Endpoints.csv").Hash} | ConvertTo-Json |
        Set-Content -LiteralPath "$out/Session.json" -Encoding utf8
}
$prior=if($FollowUp){'3B68B68FB0B2F8579239BA1D21B24BD7D3F169DF060EEF82A378EF81487DEF84'}else{$reference96}
if($hashes.Reference -ne $prior -or $hashes.Candidate -ne '8CEE042B9A6AD7796158F0B38CC618EDA3737C2C942ACCE9E4AD7FB3633A7C15'){
    throw 'Unexpected executable pair'
}
Invoke-BodyFrames $plan $out $bins $hashes $map -ReportOnly:$ReportOnly
foreach($b in $bins.Keys){if($hashes[$b] -ne (Get-FileHash $bins[$b]).Hash){throw 'Changed executable'}}
if(@(Import-Csv "$out/Frames.csv" | Where-Object accepted -eq '1').Count -ne $plan.Count){throw 'Missing runs'}
