[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Tag,
    [ValidateSet('Prepare','Native','Report')][string]$Phase='Prepare'
)
$ErrorActionPreference='Stop'
. "$PSScriptRoot/Build.ps1"
. "$PSScriptRoot/../Performance100/FramesSession.ps1"
$folder="$root/Saved/TastePerformance/$Tag"
$bin="$folder/Bin"
$bench="$bin/Bench112.exe"

function Get-TasteSeal {
    $binaries=[ordered]@{}
    foreach($name in 'Prior111.dll','Candidate112.dll','Bench112.exe','Build.json'){
        $binaries[$name]=(Get-FileHash -LiteralPath "$bin/$name").Hash
    }
    $tests=[ordered]@{}
    foreach($file in 'Bench.c','Matched.inc','Check.cjs','Run.ps1','Build.ps1',
        '../BlueprintPerformance/Adapter.c','../BlueprintPerformance/Build.ps1',
        '../Performance100/NativeApi.h','../Performance100/FramesSession.ps1',
        '../MealCore/Expected.csv',
        '../../Notes/Data/11.2/Performance/Native/Protocol.md',
        '../../Notes/Data/11.0/Performance/Native/Windows.csv',
        '../../Notes/Data/11.0/Performance/Native/Endpoints.csv',
        '../../Notes/Data/11.0/Performance/Native/NativeJobs.csv'){
        $tests[$file]=(Get-FileHash -LiteralPath "$PSScriptRoot/$file").Hash
    }
    $build=Get-Content -LiteralPath "$bin/Build.json" -Raw | ConvertFrom-Json
    if($build.prior -cne $prior -or $build.candidate -cnotmatch '^[0-9a-f]{40}$'){throw 'Invalid native revision'}
    & git -C $root diff --quiet $build.candidate -- @inputs
    if($LASTEXITCODE){throw 'Native sources differ from the sealed candidate'}
    [ordered]@{build=$build;binaries=$binaries;tests=$tests} | ConvertTo-Json -Depth 6
}
function Confirm-TasteSeal {
    if((Get-TasteSeal) -cne (Get-Content -LiteralPath "$folder/Seal.json" -Raw).TrimEnd()){
        throw 'Native code, binaries, controls or harness changed'
    }
}
function Invoke-TasteCheck([string]$Mode){
    & node "$PSScriptRoot/Check.cjs" $folder $Mode
    if($LASTEXITCODE){throw "$Mode audit failed in $folder"}
}
function Get-TastePower {
    $description=(& powercfg.exe /GetActiveScheme) -join ''
    if($LASTEXITCODE -or !$description){throw 'Cannot read power plan'}
    [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData([Text.Encoding]::UTF8.GetBytes($description)))
}
function Test-TasteOverlap([int]$Own=0){
    if(Test-FrameOverlap $Own){return $true}
    $names='Bench112','Reader112','Live112','Bench110','Reader110','Windows107','Stages107','Dense107',
        'Poses107','Clock107','Geometry','Core','Replay','Load','LiveNative','BlueprintField','BlueprintReplay',
        'LiveSmoke','JourneyStudy','Footprint','Native101','Native107','Probe107','Routes','Settlement','Match',
        'TasteCore','TasteReplay','TasteView','MealCore','MealField','MealAudit','LightSignal','Contract','Pilot'
    return @(Get-Process -Name $names -ErrorAction SilentlyContinue | Where-Object Id -ne $Own).Count -gt 0
}
function Invoke-TasteMeasurement([string]$App){
    foreach($attempt in 1..3){
        Confirm-TasteSeal
        $deadline=[datetime]::UtcNow.AddMinutes(2)
        while(Test-TasteOverlap){
            if([datetime]::UtcNow -ge $deadline){throw 'Competing job still active'}
            Start-Sleep -Seconds 2
        }
        if((Get-TastePower) -cne $plan){throw 'Power plan changed before launch'}
        $dir=(New-Item -ItemType Directory -Path "$folder/$App-$attempt").FullName
        $options=@{
            FilePath=$bench
            ArgumentList=$App.ToLowerInvariant()
            WorkingDirectory=$dir
            WindowStyle='Hidden'
            PassThru=$true
            RedirectStandardOutput="$dir/Output.csv"
            RedirectStandardError="$dir/Error.log"
        }
        $job=Start-Process @options
        $polls=$overlap=$working=$privateBytes=0
        do {
            if(Test-TasteOverlap $job.Id){$overlap++}
            $polls++
            $job.Refresh()
            if(!$job.HasExited){
                $working=[math]::Max([long]$working,$job.PeakWorkingSet64)
                $privateBytes=[math]::Max([long]$privateBytes,$job.PrivateMemorySize64)
            }
        }while(!$job.WaitForExit(1000))
        $job.WaitForExit()
        if(Test-TasteOverlap){$overlap++}
        $powerOK=(Get-TastePower) -ceq $plan
        $accept=($job.ExitCode -eq 0 -and !$overlap -and $powerOK)
        $name=if($accept){"$App.csv"}else{"$App-$attempt.csv"}
        $content=[IO.File]::ReadAllText("$dir/Output.csv").Replace("`r`n","`n")
        [IO.File]::WriteAllText("$folder/$name",$content)
        [pscustomobject][ordered]@{
            app=$App;attempt=$attempt;polls=$polls+1;overlap=$overlap;peakWS=$working;maxPrivate=$privateBytes
            powerOK=[int]$powerOK;exitCode=$job.ExitCode;accepted=[int]$accept;prior=$prior;candidate=$candidate
            sha256=(Get-FileHash -LiteralPath "$folder/$name").Hash
        } | Export-Csv -LiteralPath "$folder/NativeJobs.csv" -UseQuotes Never -Append
        Confirm-TasteSeal
        if($job.ExitCode -or !$powerOK){throw "Process failure or power change, inspect $dir"}
        Write-Output "$App attempt $attempt, overlaps $overlap, accepted $accept"
        if($accept){return}
    }
    throw "Three contaminated attempts for $App"
}

if($Phase -eq 'Prepare'){
    if(Test-Path -LiteralPath $folder){throw 'Choose a fresh tag'}
    New-Item -ItemType Directory -Path $bin | Out-Null
    & node "$PSScriptRoot/Check.cjs" --self-test
    if($LASTEXITCODE){throw 'Historical controls failed'}
    New-TasteBinaries $bin
    Get-TasteSeal | Set-Content -LiteralPath "$folder/Seal.json"
    & $bench smoke > "$folder/SmokeWindows.csv"
    if($LASTEXITCODE){throw 'Untimed window comparison failed'}
    & $bench fixture > "$folder/SmokeMatched.csv"
    if($LASTEXITCODE){throw 'Untimed matched comparison failed'}
    & $bench observer > "$folder/SmokeObserver.csv"
    if($LASTEXITCODE){throw 'Untimed observer comparison failed'}
    Invoke-TasteCheck Smoke
    Confirm-TasteSeal
    Write-Output "Prepared $folder without timing"
    return
}
Confirm-TasteSeal
if($Phase -eq 'Report'){
    if(!(Test-Path -LiteralPath "$folder/Native.done")){throw 'This tag has no completed native measurements'}
    Invoke-TasteCheck Native
    return
}

# Only the explicit Native phase invokes a timer. Never replace a valid
# slow sample. A contaminated attempt repeats the complete job.
$lock=[Threading.Mutex]::new($false,'Local\LumenlifePerformance107')
if(!$lock.WaitOne(0)){throw 'Another native review job is running'}
try {
    Invoke-TasteCheck Smoke
    New-Item -ItemType File -Path "$folder/Native.started" | Out-Null
    $candidate=(Get-Content -LiteralPath "$bin/Build.json" -Raw | ConvertFrom-Json).candidate
    $plan=Get-TastePower
    $cpu=Get-CimInstance Win32_Processor | Select-Object -First 1
    $os=Get-CimInstance Win32_OperatingSystem
    [ordered]@{cpu=$cpu.Name.Trim();cores=$cpu.NumberOfCores;ramKiB=$os.TotalVisibleMemorySize;
        os=$os.Version;powerPlanDigest=$plan} | ConvertTo-Json | Set-Content -LiteralPath "$folder/Host.json"
    Invoke-TasteMeasurement Windows
    Invoke-TasteCheck Windows
    Invoke-TasteMeasurement Matched
    Invoke-TasteCheck Native
    New-Item -ItemType File -Path "$folder/Native.done" | Out-Null
} finally {
    $lock.ReleaseMutex()
    $lock.Dispose()
}
