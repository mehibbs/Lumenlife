# Only Prepare is untimed. Each measured stage consumes the previous
# verified stage. Use one tag per sequence on a host with process visibility.
[CmdletBinding()]
param(
    [ValidateSet('Prepare','Reference','Native','Clock')][string]$Phase='Prepare',
    [Parameter(Mandatory)][ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Tag
)
$ErrorActionPreference='Stop'
. "$PSScriptRoot/Prepare.ps1"
. "$PSScriptRoot/../Performance100/FramesSession.ps1"
$folder="$root/Saved/Performance107/$Tag"
$bin="$folder/Bin"
$review="$folder/Review"
$names='Plain97','Profile97','Windows107','Stages107','Dense107','Poses107','Clock107'
$files=@($names | ForEach-Object {"$_.exe"})+@('Legacy97.dll','Legacy100.dll','Prior105.dll','Final106.dll','Build.json')
$tests=@('Native.c','Core.c','Clock.cpp','Family.h','Dense.c','Stories.h','Check.cjs','Prepare.ps1','Run.ps1',
    '../Performance97/Session.ps1','../Performance97/Check.cjs','../Performance100/FramesSession.ps1',
    '../Performance100/NativeCore.c','../Performance100/NativeApi.h','../Performance101/Native.c',
    '../Performance101/NativeReport.cjs')
function Get-ReviewSeal {
    $digests=[ordered]@{}
    foreach($file in $files){$digests[$file]=(Get-FileHash -LiteralPath "$bin/$file").Hash}
    $source=[ordered]@{}
    foreach($test in $tests){$source[$test]=(Get-FileHash -LiteralPath "$PSScriptRoot/$test").Hash}
    $build=Get-Content -LiteralPath "$bin/Build.json" -Raw | ConvertFrom-Json
    foreach($key in $revisions.Keys){if($build.revisions.$key -cne $revisions[$key]){throw "Wrong source $key"}}
    [ordered]@{build=$build;binaries=$digests;tests=$source} | ConvertTo-Json -Depth 5
}
function Test-ReviewSeal {
    $original=(Get-Content -Raw -LiteralPath "$review/Seal.json").TrimEnd()
    if((Get-ReviewSeal) -cne $original){throw 'Harness, tools or binary identity changed'}
}
function Test-ReviewOverlap([int]$Own=0){
    if(Test-FrameOverlap $Own){return $true}
    $extra=$names+@('Replay','Native101','Native107','LiveNative','Probe107','Routes','Settlement','JourneyStudy','Footprint')
    return @(Get-Process -Name $extra -ErrorAction SilentlyContinue | Where-Object Id -ne $Own).Count -gt 0
}
function Invoke-ReviewJob([string]$App,[string]$Binary,[string[]]$Options){
    foreach($attempt in 1..3){
        Test-ReviewSeal
        if(Test-ReviewOverlap){throw 'A competing job is active. Preserve this sequence.'}
        $dir=(New-Item -ItemType Directory -Path "$folder/$App-$attempt").FullName
        $argsForJob=if($Options){@{ArgumentList=$Options}}else{@{}}
        $job=Start-Process -FilePath "$bin/$Binary.exe" -WorkingDirectory $dir -WindowStyle Hidden -PassThru @argsForJob -RedirectStandardOutput "$dir/Output.csv" -RedirectStandardError "$dir/Error.log"
        $polls=$other=$ws=$privateBytes=0
        do {
            if(Test-ReviewOverlap $job.Id){$other++}
            $polls++
            $job.Refresh()
            if(!$job.HasExited){
                $ws=[math]::Max([long]$ws,$job.PeakWorkingSet64)
                $privateBytes=[math]::Max([long]$privateBytes,$job.PrivateMemorySize64)
            }
        }while(!$job.WaitForExit(1000))
        $job.WaitForExit()
        if(Test-ReviewOverlap){$other++}
        $accept=($other -eq 0 -and $job.ExitCode -eq 0)
        $name=if($accept){$App}else{"$App-$attempt"}
        $data=[IO.File]::ReadAllText("$dir/Output.csv").Replace([string][char]13,'')
        [IO.File]::WriteAllText("$review/$name.csv",$data)
        [pscustomobject][ordered]@{app=$App;attempt=$attempt;polls=$polls+1;overlap=$other;peakWS=$ws;
            maxPrivate=$privateBytes;exitCode=$job.ExitCode;accepted=[int]$accept;
            sha256=(Get-FileHash -LiteralPath "$review/$name.csv").Hash} |
            Export-Csv -LiteralPath "$review/NativeJobs.csv" -UseQuotes Never -Append
        if($job.ExitCode){throw "$App failed. Inspect $dir/Error.log and retained output"}
        Write-Output "$App attempt $attempt, $other overlaps, accepted $accept"
        if($accept){return}
        if($attempt -eq 3){throw "Three contaminated attempts for $App"}
        $until=[datetime]::UtcNow.AddMinutes(2)
        while(Test-ReviewOverlap){
            if([datetime]::UtcNow -gt $until){throw 'Competing job still active'}
            Start-Sleep -Seconds 2
        }
    }
}

if($Phase -eq 'Prepare'){
    New-Item -ItemType Directory -Path $folder | Out-Null
    New-Item -ItemType Directory -Path $bin,$review | Out-Null
    New-ReviewTools $bin
    & node "$PSScriptRoot/Check.cjs" --self-test
    if($LASTEXITCODE){throw 'Archive control failed'}
    Get-ReviewSeal | Set-Content -LiteralPath "$review/Seal.json"
    Test-ReviewSeal
    Write-Output "Prepared $review. No timings."
    return
}

$lock=[Threading.Mutex]::new($false,'Local\LumenlifePerformance107')
if(!$lock.WaitOne(0)){throw 'Another review job is running'}
try {
    Test-ReviewSeal
    if(Test-ReviewOverlap){throw 'A competing job is active'}
    $prior=@{Native='Reference';Clock='Native'}[$Phase]
    if($prior){
        if(!(Test-Path "$folder/$prior.done")){throw "Finish $prior first"}
        & node "$PSScriptRoot/Check.cjs" $review $prior
        if($LASTEXITCODE){throw 'Previous stage no longer valid'}
    }
    New-Item -ItemType File -Path "$folder/$Phase.started" | Out-Null
    if($Phase -eq 'Reference'){
        $cpu=Get-CimInstance Win32_Processor | Select-Object -First 1
        $os=Get-CimInstance Win32_OperatingSystem
        $power=(& powercfg.exe /GetActiveScheme) -join ''
        if($LASTEXITCODE -or !$power){throw 'Cannot read power plan'}
        # Avoid publishing a custom power plan name or any machine identifier.
        $plan=[Convert]::ToHexString([Security.Cryptography.SHA256]::HashData([Text.Encoding]::UTF8.GetBytes($power)))
        [ordered]@{cpu=$cpu.Name.Trim();cores=$cpu.NumberOfCores;ramKiB=$os.TotalVisibleMemorySize;
            os=$os.Version;powerPlanDigest=$plan} | ConvertTo-Json | Set-Content "$review/Host.json"
        Invoke-ReviewJob Plain97 Plain97
        Invoke-ReviewJob Profile97 Profile97
    }elseif($Phase -eq 'Native'){
        Invoke-ReviewJob Windows Windows107 measure
        Invoke-ReviewJob Stages Stages107 measure
        Invoke-ReviewJob Endpoints Poses107 @('endpoints','load')
        Invoke-ReviewJob Poses Poses107 @('measure','load')
        Invoke-ReviewJob Dense Dense107 measure
    }else{
        Invoke-ReviewJob Family Clock107 family
        Invoke-ReviewJob Stories Clock107 stories
        Invoke-ReviewJob Long Clock107 long
    }
    Test-ReviewSeal
    & node "$PSScriptRoot/Check.cjs" $review $Phase
    if($LASTEXITCODE){throw "Review failed for $Phase"}
    New-Item -ItemType File -Path "$folder/$Phase.done" | Out-Null
    Write-Output "Checked $Phase in $review"
} finally {
    $lock.ReleaseMutex()
    $lock.Dispose()
}
