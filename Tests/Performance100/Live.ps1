# One instrumented Shipping process per window, followed by untimed checks.
# Invoke-FrameTrial supplies the fixed 1920x1080 offscreen profile, -NoSound,
# -NoVSync, a fresh -UserDir and the same overlap monitor as Frames.ps1.
[CmdletBinding(DefaultParameterSetName='Run')]
param(
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag='Live',
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$BuildTag='LiveProbe100',
    [ValidateRange(1,4)][int]$Rounds=1,
    [switch]$Readback,[switch]$Body,
    [Parameter(Mandatory,ParameterSetName='Plan')][switch]$PlanOnly,
    [Parameter(Mandatory,ParameterSetName='Report')][switch]$ReportOnly
)
$ErrorActionPreference='Stop'
. "$PSScriptRoot/FramesSession.ps1"
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$src="$root/Saved/$BuildTag"
$out="$root/Saved/Performance100/$Tag"
function New-LiveWindow([int]$Round,[int]$Seed,[int]$Rule){
    $options="-LumeBench -LumeLive -LumePace10 -LumeLiveCheck -LumeSeed=$Seed"
    if($Rule -eq 4){$options+=' -LumeSocial'}
    if($Rule -eq 100){$options+=' -LumeWorkingShore'}
    if($Rule -eq 101){$options+=' -LumeLoad'}
    if($Seed -eq 709){$options+=' -LumeReadback100'}
    [pscustomobject][ordered]@{
        name="$Round-$Seed-$Rule";seed=$Seed;rule=$Rule
        first=if($Seed -eq 71028){21438}else{9600}
        build='Live100';options=$options
    }
}
$rules=if($Body){3,4,100,101}else{3,4,100}
$plan=@(
    foreach($round in 1..$Rounds){
        $windows=@(
            foreach($rule in $rules){New-LiveWindow $round 91638 $rule}
            New-LiveWindow $round 71028 100
        )
        if(!($round%2)){[array]::Reverse($windows)}
        $windows
    }
    if($Readback){foreach($rule in $rules){New-LiveWindow 0 709 $rule}}
)
if($PlanOnly){return $plan}
if(!$ReportOnly){
    if(Test-Path -LiteralPath $out){throw "Use a fresh -Tag or -ReportOnly for $out"}
    $exe=Get-FrameBinary "$src/Windows"
    $reader="$src/LiveNative.exe"
    $build=Get-Content -LiteralPath "$src/LiveBuild.json" -Raw | ConvertFrom-Json
    function Confirm-LiveBuild {
        if((Get-FileHash -LiteralPath $exe).Hash -ne $build.probe -or
           (Get-FileHash -LiteralPath $reader).Hash -ne $build.reader -or
           $build.probe -eq $build.original){throw 'Live executable or independent reader changed'}
    }
    Confirm-LiveBuild
    Wait-FrameSlot
    New-Item -ItemType Directory -Path $out | Out-Null
    $jobs=[Collections.Generic.List[object]]::new()
    foreach($window in $plan){
        foreach($attempt in 1..3){
            $run="$($window.name)-$attempt"
            $dir="$out/$run"
            Write-Host "Running $run"
            Invoke-FrameTrial $window $dir $exe $build.probe
            $load=Import-Csv -LiteralPath "$dir/Load.csv"
            $jobs.Add([ordered]@{run=$run;name=$window.name;attempt=$attempt})
            if([int]$load.overlap -eq 0){break}
            if($attempt -eq 3){throw "Three contaminated attempts for $run"}
            Write-Warning "Overlap in $run. Repeating this window."
        }
    }
    Confirm-LiveBuild
    # Reconstruct observed endpoints after the last launch. Never run the
    # independent reader beside a measured game.
    foreach($job in $jobs){
        $dir="$out/$($job.run)"
        $window=$plan | Where-Object name -EQ $job.name
        $states=@(Import-Csv -LiteralPath "$dir/Saved/LiveState.csv")
        $last=[int]$states[-1].tick
        if(($window.seed -eq 709 -and $last -ne 116080) -or
           ($window.seed -ne 709 -and ($last -le $window.first -or $last -gt $window.first+8000))){
            throw "Unexpected endpoint $last in $dir"
        }
        Wait-FrameSlot
        & $reader $window.seed $window.rule $window.first $last > "$dir/Native.csv"
        if($LASTEXITCODE){throw "Independent live replay failed ($LASTEXITCODE) in $dir"}
        $job.native=(Get-FileHash -LiteralPath "$dir/Native.csv").Hash
    }
    Confirm-LiveBuild
    [ordered]@{build=$build;rounds=$Rounds;readback=[bool]$Readback;body=[bool]$Body;plan=$plan;jobs=$jobs} |
        ConvertTo-Json -Depth 6 | Set-Content -LiteralPath "$out/LiveSession.json" -Encoding utf8
}
& node "$PSScriptRoot/LiveCheck.cjs" $out
if($LASTEXITCODE){throw "Live verification failed. See $out"}
Write-Output "Live results $out"
