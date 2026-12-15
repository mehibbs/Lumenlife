# Check and Plan never measure. Seal prepares both readers once. Only the
# explicit Measure stages start timers or games. Use the same tag and mode
# throughout, with -Load only for an enabled and approved 101 candidate.
[CmdletBinding()]
param(
    [ValidateSet('Check','Plan','Seal','MeasureNative','MeasureFrames','Report')][string]$Stage='Check',
    [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Tag,
    [ValidatePattern('^(HEAD|[0-9a-f]{40})$')][string]$Candidate='HEAD',
    [string]$Windows,[string]$Baseline,[switch]$Load
)
$ErrorActionPreference='Stop'
. "$PSScriptRoot/Prepare.ps1"
. "$PSScriptRoot/Frames.ps1"
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$mode=if($Load){'load'}else{'original'}
$plan=@(Get-BodyPlan $Load)
if($Stage -eq 'Plan'){return $plan}
if(!$Tag){
    if($Stage -ne 'Check'){throw 'Supply a unique session tag'}
    $Tag='Check-'+[guid]::NewGuid().ToString('N')
}
$out="$root/Saved/Shore101B/$Tag"

function Test-ReleaseArchive {
    & git -C $root diff --quiet $release100 -- Notes/Data/10.0/Performance Notes/Data/10.0/Reeds
    if($LASTEXITCODE){throw 'The released performance or meal archive changed'}
    & node "$PSScriptRoot/../Performance100/NativeCheck.cjs" --archive
    if($LASTEXITCODE){throw 'Failed 10.0 native archive check'}
    & node "$PSScriptRoot/../ReedOutcomes/Check.cjs"
    if($LASTEXITCODE){throw 'Failed 10.0 reed archive check'}
}
function Test-SealedFiles($Seal){
    if($Seal.reference -ne $release100 -or $Seal.mode -ne $mode){throw 'Reference or -Load selection changed'}
    if($Seal.digests.Reference -ne $package100 -or $Seal.digests.Candidate -eq $package100 -or
       $Seal.digests.Candidate -notmatch '^[a-f0-9]{64}$'){throw 'Wrong Shipping identity'}
    foreach($file in 'Build.json','Native101.exe','Native100.dll','Endpoints.csv'){
        if((Get-FileHash -LiteralPath "$out/$file").Hash -ne $Seal.files[$file]){throw "Sealed file changed $file"}
    }
    $build=Get-Content "$out/Build.json" -Raw | ConvertFrom-Json
    if($build.candidate -ne $Seal.revision -or $build.reference -ne $release100){throw 'Native source identity changed'}
    foreach($source in $controls){
        if((Get-FileHash -LiteralPath "$PSScriptRoot/$source").Hash -ne $Seal.harness[$source]){
            throw "Harness changed $source"
        }
    }
}
$controls='Run.ps1','Prepare.ps1','../NativeExport.ps1','Frames.ps1','Native.c','NativeReport.cjs',
          '../Performance100/FramesData.ps1','../Performance100/FramesSession.ps1','../Performance100/NativeApi.h'
function Invoke-HotTrials([string]$Dir){
    foreach($attempt in 1..3){
        Wait-FrameSlot
        $folder=(New-Item -ItemType Directory -Path "$Dir/Trial$attempt").FullName
        $job=Start-Process -FilePath "$out/Native101.exe" -ArgumentList 'measure',$mode -WorkingDirectory $folder -WindowStyle Hidden -PassThru -RedirectStandardOutput "$folder/Native.csv" -RedirectStandardError "$folder/Error.txt"
        $polls=$other=0
        do {
            if(Test-FrameOverlap $job.Id){$other++}
            $polls++
        }while(!$job.WaitForExit(1000))
        if(Test-FrameOverlap){$other++}
        [pscustomobject]@{attempt=$attempt;polls=$polls+1;overlap=$other;exitCode=$job.ExitCode} |
            Export-Csv -LiteralPath "$Dir/Jobs.csv" -UseQuotes Never -Append
        if($job.ExitCode){throw "Hot replay failed. Inspect $folder/Error.txt"}
        if(!$other){return}
    }
    throw 'Three native attempts overlapped other jobs'
}
function Write-HotReport([string]$Dir){
    $jobs=@(Import-Csv -LiteralPath "$Dir/Jobs.csv")
    if(!$jobs.Count -or $jobs.Count -gt 3){throw 'Incomplete native controls'}
    foreach($i in 1..$jobs.Count){
        $j=$jobs[$i-1]
        if($j.attempt -ne "$i" -or $j.exitCode -ne '0' -or [int]$j.polls -lt 2 -or
           $j.overlap -notmatch '^\d+$' -or ([int]$j.overlap -eq 0) -ne ($i -eq $jobs.Count)){
            throw 'Missing or contaminated native controls'
        }
    }
    & node "$PSScriptRoot/NativeReport.cjs" "$Dir/Trial$($jobs.Count)" $mode
    if($LASTEXITCODE){throw 'Native report failed'}
}

if($Stage -in 'Check','Seal'){
    Test-ReleaseArchive
    $revision=git -C $root rev-parse --verify "$Candidate^{commit}"
    if($LASTEXITCODE){throw 'Cannot resolve candidate source'}
    $out=(New-Item -ItemType Directory -Path $out).FullName
    New-BodyReader $root $out $revision
    & "$out/Native101.exe" check $mode
    if($LASTEXITCODE){throw 'Untimed matched tick failed'}
    & node "$PSScriptRoot/NativeReport.cjs" --self-test
    if($LASTEXITCODE){throw 'Native report fixture failed'}
    if($Stage -eq 'Check'){
        & "$PSScriptRoot/FramesCheck.ps1" -Scratch $out
        Write-Output "Untimed controls $out"
        return
    }
    & "$out/Native101.exe" ready $mode
    if($LASTEXITCODE){throw 'Selected native mechanics are unavailable'}
    if(!$Windows){throw 'Supply -Windows with the 10.1 candidate package'}
    if(!$Baseline){$Baseline="$root/Saved/WithinReach100b/Windows"}
    $paths=@{Reference=Get-FrameBinary $Baseline;Candidate=Get-FrameBinary $Windows}
    $digests=@{}
    foreach($build in $paths.Keys){$digests[$build]=(Get-FileHash -LiteralPath $paths[$build]).Hash}
    if($digests.Reference -ne $package100 -or $digests.Candidate -eq $package100){throw 'Wrong Shipping binary'}
    & "$out/Native101.exe" endpoints $mode > "$out/Endpoints.csv"
    if($LASTEXITCODE){throw 'Native endpoints or Sea 71028 failed'}
    $null=Get-BodyEndpoints (Import-Csv "$out/Endpoints.csv") $Load
    $files=@{}
    foreach($name in 'Build.json','Native101.exe','Native100.dll','Endpoints.csv'){
        $files[$name]=(Get-FileHash -LiteralPath "$out/$name").Hash
    }
    $harness=@{}
    foreach($source in $controls){$harness[$source]=(Get-FileHash -LiteralPath "$PSScriptRoot/$source").Hash}
    $seal=[ordered]@{reference=$release100;revision=$revision;mode=$mode;files=$files;
        harness=$harness;paths=$paths;digests=$digests}
    Test-SealedFiles $seal
    $seal | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath "$out/Seal.json"
    Write-Output "Sealed $revision $mode with $($plan.Count) planned launches. No timings."
    return
}

$seal=Get-Content "$out/Seal.json" -Raw | ConvertFrom-Json -AsHashtable
Test-SealedFiles $seal
$ref=Get-BodyEndpoints (Import-Csv "$out/Endpoints.csv") $Load
if($Stage -eq 'Report'){
    Write-HotReport "$out/Native"
    Invoke-BodyFrames $plan "$out/Frames" @{} $seal.digests $ref -ReportOnly
    return
}
$lock=[Threading.Mutex]::new($false,'Local\LumenlifePerformance101')
if(!$lock.WaitOne(0)){throw 'Another body comparison is active'}
try {
    Wait-FrameSlot
    if($Stage -eq 'MeasureNative'){
        $dir=(New-Item -ItemType Directory -Path "$out/Native").FullName
        Invoke-HotTrials $dir
        Write-HotReport $dir
    }else{
        foreach($build in 'Reference','Candidate'){
            if((Get-FileHash -LiteralPath $seal.paths[$build]).Hash -ne $seal.digests[$build]){throw "$build package changed"}
        }
        $dir=(New-Item -ItemType Directory -Path "$out/Frames").FullName
        Invoke-BodyFrames $plan $dir $seal.paths $seal.digests $ref
        foreach($build in 'Reference','Candidate'){
            if((Get-FileHash -LiteralPath $seal.paths[$build]).Hash -ne $seal.digests[$build]){throw "$build package changed"}
        }
    }
} finally {
    $lock.ReleaseMutex()
    $lock.Dispose()
}
