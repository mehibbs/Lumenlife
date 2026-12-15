#requires -Version 7
[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag,
    [ValidatePattern('^[0-9a-f]{40}$')][string]$CompareCommit,
    [ValidateSet('Prepare','Native','Report')][string]$Phase='Prepare'
)
$ErrorActionPreference='Stop'
. "$PSScriptRoot/Build.ps1"
. "$PSScriptRoot/../Performance100/FramesSession.ps1"
$folder="$root/Saved/ReturnNative/$Tag"
$bin="$folder/Bin"
$bench="$bin/ReturnNative.exe"

function Get-ReturnSeal {
    $hashes=[ordered]@{}
    foreach($file in 'Native112.dll','Native128.dll','ReturnNative.exe','Build.json'){
        $hashes[$file]=(Get-FileHash -LiteralPath "$bin/$file").Hash
    }
    foreach($file in 'Bench.c','Clock.cpp','Clock.h','Build.ps1','Run.ps1','Check.cjs','Expected.csv',
        '../BlueprintPerformance/Adapter.c','../Performance100/NativeApi.h','../Performance100/FramesSession.ps1',
        '../Performance107/Prepare.ps1','../Performance97/Session.ps1'){
        $hashes[$file]=(Get-FileHash -LiteralPath "$PSScriptRoot/$file").Hash
    }
    $hashes | ConvertTo-Json
}

function Confirm-ReturnSeal {
    Confirm-ReturnSources
    $build = Get-Content -Raw -LiteralPath "$bin/Build.json" | ConvertFrom-Json
    if ($build.prior -cne $prior -or $build.candidate -cne $candidate) {
        throw 'Prepared revisions differ. Use the same -CompareCommit in each phase.'
    }
    $seal=Get-Content -Raw -LiteralPath "$folder/Seal.json"
    if($seal.TrimEnd() -cne (Get-ReturnSeal)){throw 'Binary, controls or adapter changed. Prepare a fresh tag.'}
}

function Test-ReturnOverlap([int]$Own=0) {
    if(Test-FrameOverlap $Own){return $true}
    $names='ReturnNative','FastTrace','FastCheck','Bench112','Bench110','Reader112','Clock107',
        'Replay','TasteReplay','TasteCore','NativeReader112','Windows107','Stages107','History129',
        'Live112','Native107','LiveNative','Native101','MealField','BlueprintField','Coast'
    return @(Get-Process -Name $names -ErrorAction SilentlyContinue | Where-Object Id -ne $Own).Count -gt 0
}

function Get-ReturnPower {
    $description=(& powercfg.exe /GetActiveScheme) -join ''
    if($LASTEXITCODE -or !$description){throw 'Cannot read power plan'}
    [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData([Text.Encoding]::UTF8.GetBytes($description)))
}

function Write-ReturnReport([string]$Csv) {
    $summary=& node "$PSScriptRoot/Check.cjs" report $Csv
    if($LASTEXITCODE){throw 'Native comparison audit failed'}
    $summary | Set-Content -LiteralPath "$folder/Summary.csv"
    $alerts=@($summary | ConvertFrom-Csv | Where-Object decision -eq investigate)
    Write-Output "Verified 192 arms, $($alerts.Count) paired medians over +20%. See $folder/Summary.csv"
    if($alerts.Count){$alerts | Format-Table seed,rule,metric,medianChangePct}
}

function Invoke-ReturnNative {
    if(Test-ReturnOverlap){throw 'Competing job active'}
    New-Item -ItemType File -Path "$folder/Native.started" | Out-Null
    $power=Get-ReturnPower
    $cpu=Get-CimInstance Win32_Processor | Select-Object -First 1
    $os=Get-CimInstance Win32_OperatingSystem
    [ordered]@{
        cpu=$cpu.Name.Trim()
        cores=$cpu.NumberOfCores
        ramKiB=$os.TotalVisibleMemorySize
        os=$os.Version
        powerPlanDigest=$power
        display=Get-CimInstance Win32_VideoController | Select-Object Name,DriverVersion
    } | ConvertTo-Json -Depth 4 | Set-Content "$folder/Host.json"
    foreach($attempt in 1..3){
        Confirm-ReturnSeal
        Wait-FrameSlot
        if(Test-ReturnOverlap){throw 'Competing job active before launch'}
        if((Get-ReturnPower) -cne $power){throw 'Power plan changed before launch'}
        $dir=(New-Item -ItemType Directory -Path "$folder/Attempt-$attempt").FullName
        Get-Process | Select-Object ProcessName,Id,CPU | Export-Csv "$dir/Before.csv"
        $options=@{
            FilePath=$bench
            ArgumentList='measure'
            WorkingDirectory=$dir
            WindowStyle='Hidden'
            PassThru=$true
            RedirectStandardOutput="$dir/Windows.csv"
            RedirectStandardError="$dir/Error.log"
        }
        $job=Start-Process @options
        $polls=$overlap=$peak=$privateBytes=0
        try {
            do {
                if(Test-ReturnOverlap $job.Id){$overlap++}
                $polls++
                $job.Refresh()
                if(!$job.HasExited){
                    $peak=[math]::Max([long]$peak,$job.PeakWorkingSet64)
                    $privateBytes=[math]::Max([long]$privateBytes,$job.PrivateMemorySize64)
                }
            }while(!$job.WaitForExit(1000))
        } finally {
            $job.WaitForExit()
        }
        if(Test-ReturnOverlap){$overlap++}
        Get-Process | Select-Object ProcessName,Id,CPU | Export-Csv "$dir/After.csv"
        $stable=(Get-ReturnPower) -ceq $power
        $csv="$dir/Windows.csv"
        $accepted=$stable -and !$overlap -and $job.ExitCode -eq 0
        [pscustomobject][ordered]@{
            attempt=$attempt
            polls=$polls+1
            overlap=$overlap
            peakWS=$peak
            maxPrivate=$privateBytes
            powerOK=[int]$stable
            exitCode=$job.ExitCode
            accepted=[int]$accepted
            sha256=(Get-FileHash -LiteralPath $csv).Hash
        } | Export-Csv -LiteralPath "$folder/Jobs.csv" -UseQuotes Never -Append
        Confirm-ReturnSeal
        if(!$stable -or $job.ExitCode){throw "Power change or native failure. Inspect $dir"}
        & node "$PSScriptRoot/Check.cjs" report $csv | Out-Null
        if($LASTEXITCODE){throw "Invalid result in $dir"}
        if(!$accepted){continue}
        Write-ReturnReport $csv
        New-Item -ItemType File -Path "$folder/Native.done" | Out-Null
        return
    }
    throw 'Three contaminated attempts. Review the host before any further work.'
}

if($Phase -eq 'Prepare'){
    if(Test-Path -LiteralPath $folder){throw 'Choose a fresh tag'}
    New-Item -ItemType Directory -Path $bin | Out-Null
    New-ReturnNative $bin
    Get-ReturnSeal | Set-Content "$folder/Seal.json"
    & $bench smoke > "$folder/Smoke.csv"
    if($LASTEXITCODE){throw 'Untimed native fixture failed'}
}
Confirm-ReturnSeal
& node "$PSScriptRoot/Check.cjs" smoke "$folder/Smoke.csv"
if($LASTEXITCODE){throw 'Untimed parity audit failed'}
if($Phase -eq 'Prepare'){
    Write-Output "Prepared without timing in $folder"
    return
}
if($Phase -eq 'Report'){
    if(!(Test-Path -LiteralPath "$folder/Native.done")){throw 'Incomplete native job'}
    $jobs=@(Import-Csv -LiteralPath "$folder/Jobs.csv")
    if($jobs.Count -notin 1..3){throw 'Invalid attempt count'}
    foreach($record in $jobs){
        $index=[array]::IndexOf($jobs,$record)+1
        $csv="$folder/Attempt-$index/Windows.csv"
        if($record.attempt -ne "$index" -or $record.exitCode -ne '0' -or $record.powerOK -ne '1' -or
            [int]$record.polls -lt 2 -or [int]$record.overlap -lt 0 -or
            ([int]$record.overlap -eq 0) -ne ($index -eq $jobs.Count) -or
            [int]$record.accepted -ne [int]($index -eq $jobs.Count) -or
            (Get-FileHash -LiteralPath $csv).Hash -cne $record.sha256){throw 'Invalid attempt evidence'}
    }
    Write-ReturnReport $csv
    return
}

# Only this explicit phase may use timers. Never overwrite a valid run.
$lock=[Threading.Mutex]::new($false,'Local\LumenlifePerformance107')
if(!$lock.WaitOne(0)){throw 'Another native review job is running'}
try {
    Invoke-ReturnNative
} finally {
    $lock.ReleaseMutex()
    $lock.Dispose()
}
