[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Tag,
    [ValidateSet('Prepare','Endpoints','Live','Native','Report')][string]$Phase='Prepare',
    [ValidateSet(91638,91932,709)][int]$Seed=91638,
    [ValidateRange(9601,116080)][int]$Last
)
$ErrorActionPreference='Stop'
. "$PSScriptRoot/Build.ps1"
. "$PSScriptRoot/../Performance100/FramesSession.ps1"
$folder="$root/Saved/BlueprintPerformance/$Tag"
$bin="$folder/Bin"
$reader="$bin/Reader110.exe"
$bench="$bin/Bench110.exe"

function Get-BlueprintSeal {
    $binary=[ordered]@{}
    foreach($name in 'Prior106.dll','Candidate110.dll','Bench110.exe','Reader110.exe','Build.json'){
        $binary[$name]=(Get-FileHash -LiteralPath "$bin/$name").Hash
    }
    $source=[ordered]@{}
    foreach($file in 'Adapter.c','Bench.c','Checkpoints.h','Reader.c','Check.cjs','Blueprint.csv','Run.ps1','Build.ps1',
        '../NativeExport.ps1','../Performance100/LiveTrace.h','../Performance100/NativeApi.h','../Performance100/FramesSession.ps1'){
        $source[$file]=(Get-FileHash -LiteralPath "$PSScriptRoot/$file").Hash
    }
    $build=Get-Content -Raw -LiteralPath "$bin/Build.json" | ConvertFrom-Json
    if($build.prior -cne $prior -or $build.candidate -cnotmatch '^[a-f0-9]{40}$'){throw 'Invalid source revision'}
    & git -C $root diff --quiet $build.candidate -- @inputs
    if($LASTEXITCODE){throw 'Prepared native code differs from this checkout'}
    [ordered]@{build=$build;binaries=$binary;tests=$source} | ConvertTo-Json -Depth 6
}
function Confirm-BlueprintSeal {
    if((Get-BlueprintSeal) -cne (Get-Content -LiteralPath "$folder/Seal.json" -Raw).TrimEnd()){
        throw 'Changed sources, native binaries or harness'
    }
}
function Invoke-BlueprintCheck([string]$Mode){
    & node "$PSScriptRoot/Check.cjs" $folder $Mode $Seed $Last
    if($LASTEXITCODE){throw "$Mode check failed in $folder"}
}
function Export-BlueprintRows([string]$File,[string]$Program,[string[]]$Options){
    $path="$folder/$File.csv"
    if(Test-Path -LiteralPath $path){throw "Output already exists at $path"}
    & $Program @Options > $path
    if($LASTEXITCODE){throw "Native reader failed in $File"}
}
function Get-BlueprintPower {
    $description=(& powercfg.exe /GetActiveScheme) -join ''
    if($LASTEXITCODE -or !$description){throw 'Cannot read power plan'}
    [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData([Text.Encoding]::UTF8.GetBytes($description)))
}
function Test-BlueprintOverlap([int]$Own=0){
    if(Test-FrameOverlap $Own){return $true}
    $names='Reader110','Bench110','Windows107','Stages107','Dense107','Poses107','Clock107',
        'Geometry','Core','Replay','Load','LiveNative','BlueprintField','BlueprintReplay','LiveSmoke',
        'JourneyStudy','Footprint','Native101','Native107','Probe107','Routes','Settlement','Match'
    return @(Get-Process -Name $names -ErrorAction SilentlyContinue | Where-Object Id -ne $Own).Count -gt 0
}
function Invoke-BlueprintMeasurement([string]$App){
    foreach($attempt in 1..3){
        Confirm-BlueprintSeal
        $deadline=[datetime]::UtcNow.AddMinutes(2)
        while(Test-BlueprintOverlap){
            if([datetime]::UtcNow -ge $deadline){throw 'Competing job still active'}
            Start-Sleep -Seconds 2
        }
        if((Get-BlueprintPower) -ne $plan){throw 'Power plan changed before launch'}
        $dir=(New-Item -ItemType Directory -Path "$folder/$App-$attempt").FullName
        $job=Start-Process -FilePath $bench -ArgumentList $App.ToLowerInvariant() -WorkingDirectory $dir -WindowStyle Hidden -PassThru -RedirectStandardOutput "$dir/Output.csv" -RedirectStandardError "$dir/Error.log"
        $polls=$overlap=$working=$privateBytes=0
        do {
            if(Test-BlueprintOverlap $job.Id){$overlap++}
            $polls++
            $job.Refresh()
            if(!$job.HasExited){
                $working=[math]::Max([long]$working,$job.PeakWorkingSet64)
                $privateBytes=[math]::Max([long]$privateBytes,$job.PrivateMemorySize64)
            }
        }while(!$job.WaitForExit(1000))
        $job.WaitForExit()
        if(Test-BlueprintOverlap){$overlap++}
        $powerOK=(Get-BlueprintPower) -ceq $plan
        $accept=($job.ExitCode -eq 0 -and !$overlap -and $powerOK)
        $file=if($accept){"$App.csv"}else{"$App-$attempt.csv"}
        [IO.File]::WriteAllText("$folder/$file",[IO.File]::ReadAllText("$dir/Output.csv").Replace("`r`n","`n"))
        [pscustomobject][ordered]@{app=$App;attempt=$attempt;polls=$polls+1;overlap=$overlap;
            peakWS=$working;maxPrivate=$privateBytes;powerOK=[int]$powerOK;exitCode=$job.ExitCode;
            accepted=[int]$accept;sha256=(Get-FileHash -LiteralPath "$folder/$file").Hash} |
            Export-Csv -LiteralPath "$folder/NativeJobs.csv" -UseQuotes Never -Append
        Confirm-BlueprintSeal
        if($job.ExitCode -or !$powerOK){throw "Process failure or power change, inspect $dir"}
        Write-Output "$App attempt $attempt, overlaps $overlap, accepted $accept"
        if($accept){return}
    }
    throw "Three contaminated attempts for $App"
}

if($Phase -eq 'Prepare'){
    if(Test-Path -LiteralPath $folder){throw 'Choose a fresh tag'}
    New-Item -ItemType Directory -Path $bin | Out-Null
    New-BlueprintBinaries $bin
    Get-BlueprintSeal | Set-Content -LiteralPath "$folder/Seal.json"
    Export-BlueprintRows SmokeWindows $bench smoke
    Export-BlueprintRows SmokePoses $bench fixture
    Export-BlueprintRows SmokeFrames $reader smoke
    Export-BlueprintRows SmokeLive $reader trace
    Invoke-BlueprintCheck Smoke
    Confirm-BlueprintSeal
    Write-Output "Prepared $folder without timing"
    return
}
Confirm-BlueprintSeal
if($Phase -eq 'Endpoints'){
    Export-BlueprintRows Endpoints $reader endpoints
    Invoke-BlueprintCheck Endpoints
    Confirm-BlueprintSeal
    return
}
if($Phase -eq 'Live'){
    if(!$Last -or ($Seed -eq 709 -and $Last -ne 116080)){throw 'Specify the observed final tick, or 116080 for readback'}
    Export-BlueprintRows "Live-$Seed-110-$Last" $reader @("$Seed",'110','9600',"$Last")
    Invoke-BlueprintCheck Live
    Confirm-BlueprintSeal
    return
}
if($Phase -eq 'Report'){Invoke-BlueprintCheck Native;return}

# Only this phase invokes a timer. One monitored process at a time. Repeat
# the entire job, including both orders, only on detected interference.
$lock=[Threading.Mutex]::new($false,'Local\LumenlifePerformance107')
if(!$lock.WaitOne(0)){throw 'Another native review job is running'}
try {
    Invoke-BlueprintCheck Smoke
    Invoke-BlueprintCheck Endpoints
    New-Item -ItemType File -Path "$folder/Native.started" | Out-Null
    $plan=Get-BlueprintPower
    $cpu=Get-CimInstance Win32_Processor | Select-Object -First 1
    $os=Get-CimInstance Win32_OperatingSystem
    [ordered]@{cpu=$cpu.Name.Trim();cores=$cpu.NumberOfCores;ramKiB=$os.TotalVisibleMemorySize;
        os=$os.Version;powerPlanDigest=$plan} | ConvertTo-Json | Set-Content -LiteralPath "$folder/Host.json"
    Invoke-BlueprintMeasurement Windows
    Invoke-BlueprintCheck Windows
    Invoke-BlueprintMeasurement Poses
    Invoke-BlueprintCheck Native
    New-Item -ItemType File -Path "$folder/Native.done" | Out-Null
} finally {
    $lock.ReleaseMutex()
    $lock.Dispose()
}
