#requires -Version 7
# Check is CPU-only. Run needs a compiled editor or Windows package and the
# exclusive graphics and timing slot. Every launch receives a new profile.
[CmdletBinding()]
param(
    [ValidateSet('Check','Run','Report')][string]$Phase = 'Check',
    [Parameter(Mandatory)][ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag,
    [string]$Windows,
    [ValidatePattern('^[0-9A-Fa-f]{64}$')][string]$ExpectedSHA256,
    [string]$Engine = (Join-Path $env:ProgramFiles 'Epic Games/UE_5.8')
)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot/../Performance97/Session.ps1"
. "$PSScriptRoot/../Performance100/FramesSession.ps1"
$folder = "$root/Saved/FastForward/$Tag"
$reader = "$folder/Reference.exe"
$head = git -C $root rev-parse HEAD
if ($LASTEXITCODE) { throw 'Cannot identify the checkout' }
$dirty = git -C $root status --porcelain -- LumenCore Source Tests/FastForward
if ($LASTEXITCODE) { throw 'Cannot inspect probe inputs' }
$seeds = 91932,91638
$speeds = 100,300

function Test-StageAnchors {
    $stage = Get-Content -LiteralPath "$root/Source/Lumenlife/Landfall.cpp" -Raw
    $hooks = 'Performance97/BuildProbe.ps1','Performance97/DrawHooks.ps1','Performance100/LiveBuild.ps1','FormsDelivery/Build.ps1'
    foreach ($hook in $hooks) {
        $source = Get-Content -LiteralPath "$root/Tests/$hook" -Raw
        $matchesFound = [regex]::Matches($source, 'Edit-Once \$stage ''([^'']+)''|\$last=''([^'']+)''')
        if (!$matchesFound.Count) { throw "Missing source anchors in $hook" }
        foreach ($item in $matchesFound) {
            $anchor = $item.Groups[1].Value + $item.Groups[2].Value
            if ([regex]::Matches($stage, [regex]::Escape($anchor)).Count -ne 1) {
                throw "Expected one stage anchor in $hook for $anchor"
            }
        }
    }
    Write-Output 'PASS stage source anchors'
}

function Get-FastArguments([int]$Seed, [int]$Speed, [string]$Case) {
    if (!$Windows) {
        '"'+$root+'/Lumenlife.uproject"'
        '-game'
    }
    @(
        '-RenderOffscreen','-windowed','-ResX=1920','-ResY=1080',
        '-ForceRes','-NoVSync','-NoLoadingScreen','-Unattended','-NoP4','-NoSplash','-NoSound','-NoLiveCoding',
        '-NoCrashDialog','-NoScreenMessages','-ddc=InstalledNoZenLocalFallback','-LumeProof','-LumeFastForwardProof',
        "-LumeSeed=$Seed","-LumeFastSpeed=$Speed",('-UserDir="'+$Case+'/Profile"'),('-abslog="'+$Case+'/Game.log"')
    )
}

function Read-FastClock([string]$Line, [int]$Seed, [int]$Speed) {
    $pattern = '^LUMEN_FAST_DONE seed=(\d+) speed=(\d+) startUs=(\d+) endUs=(\d+) actual=(\d+\.\d{6}) frames=(\d+) stopUs=(\d+) returnUs=(\d+) lossUs=(\d+) lossReturnUs=(\d+)$'
    if ($Line -cnotmatch $pattern) { throw 'Missing wall-clock sample' }
    if ([int]$Matches[1] -ne $Seed -or [int]$Matches[2] -ne $Speed) { throw 'Wrong workload' }
    $elapsed = [long]$Matches[4] - [long]$Matches[3]
    if ($elapsed -le 0 -or [long]$Matches[3] -le 0 -or [int]$Matches[6] -lt 1) { throw 'Invalid interval' }
    $rate = 3600.0 * 1000000 / $elapsed
    if ([math]::Abs($rate - [double]$Matches[5]) -gt 0.000001) { throw 'Incorrect achieved rate' }
    if ([long]$Matches[7] -gt [long]$Matches[8] -or [long]$Matches[9] -gt [long]$Matches[10]) { throw 'Invalid Stop interval' }
    [pscustomobject]@{
        seed = $Seed
        requested = $Speed
        actual = $rate
        seconds = $elapsed / 1000000.0
        frames = [int]$Matches[6]
        stopMs = [long]$Matches[7] / 1000.0
        returnMs = [long]$Matches[8] / 1000.0
        lossMs = [long]$Matches[9] / 1000.0
        lossReturnMs = [long]$Matches[10] / 1000.0
        rateOK = [math]::Abs($rate / $Speed - 1) -le .01
        stopOK = [long]$Matches[7] -le 100000 -and [long]$Matches[9] -le 100000
    }
}

if ($Phase -eq 'Check') {
    Test-StageAnchors
    & "$PSScriptRoot/Session.ps1" -Tag $Tag -Hour
    foreach ($seed in $seeds) {
        & $reader $seed > "$folder/Native-$seed.csv"
        if ($LASTEXITCODE) { throw "Native reference failed for $seed" }
        Get-Content -LiteralPath "$folder/Native-$seed.csv"
        foreach ($speed in $speeds) {
            $flags = Get-FastArguments $seed $speed "$folder/$seed-$speed"
            if ($flags -notcontains '-LumeFastForwardProof' -or $flags -notcontains '-LumeProof' -or
                $flags -notcontains "-LumeSeed=$seed" -or $flags -notcontains "-LumeFastSpeed=$speed" -or
                !($flags -like '-UserDir=*')) { throw 'Invalid proof arguments' }
        }
    }
    [ordered]@{
        head = $head
        dirty = [bool]$dirty
        reader = (Get-FileHash -LiteralPath $reader).Hash
    } | ConvertTo-Json | Set-Content -LiteralPath "$folder/Build.json"
    Write-Output "PASS CPU checks in $folder. No editor launched."
    return
}

$build = Get-Content -Raw -LiteralPath "$folder/Build.json" | ConvertFrom-Json
if ($build.dirty -or $dirty -or $head -cne $build.head -or $build.reader -cne (Get-FileHash -LiteralPath $reader).Hash) {
    throw 'Repeat Check with a fresh tag on the clean intended source'
}
Add-Type -AssemblyName System.Drawing
if ($Windows) {
    $executable = Get-FrameBinary $Windows
    $module = $executable
    if (!$ExpectedSHA256 -or (Get-FileHash -LiteralPath $module).Hash -ne $ExpectedSHA256) {
        throw 'Supply the matching archived Shipping hash'
    }
    $working = Split-Path -Parent $executable
} else {
    $executable = "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
    $module = "$root/Binaries/Win64/UnrealEditor-Lumenlife.dll"
    $working = $root
}

function Invoke-FastCase([int]$Seed, [int]$Speed, [string]$Case) {
    if (Test-FrameOverlap) { throw 'Competing job active' }
    New-Item -ItemType Directory -Path "$Case/Profile" | Out-Null
    $power = powercfg.exe /GetActiveScheme
    if ($LASTEXITCODE -or !$power) { throw 'Cannot read power plan' }
    Get-Process | Select-Object ProcessName,Id,CPU | Export-Csv -LiteralPath "$Case/Before.csv"
    $options = @{
        FilePath = $executable
        WorkingDirectory = $working
        ArgumentList = Get-FastArguments $Seed $Speed $Case
        WindowStyle = 'Hidden'
        PassThru = $true
    }
    $start = [DateTime]::UtcNow
    $job = Start-Process @options
    Write-Output "Offscreen wild $Seed at $Speed, PID $($job.Id), $Case"
    $overlaps = 0
    while (!$job.WaitForExit(1000)) {
        if (Test-FrameOverlap $job.Id) { ++$overlaps }
        if ([DateTime]::UtcNow -gt $start.AddMinutes(10)) { throw "Timeout. Inspect PID $($job.Id) before releasing the slot." }
    }
    $job.WaitForExit()
    $stable = (powercfg.exe /GetActiveScheme) -ceq $power
    [ordered]@{
        head = $head
        module = (Get-FileHash -LiteralPath $module).Hash
        power = $power
        stable = $stable
        overlaps = $overlaps
        exitCode = $job.ExitCode
    } | ConvertTo-Json | Set-Content -LiteralPath "$Case/Host.json"
}

function Test-FastCase([int]$Seed, [int]$Speed, [string]$Case) {
    $hostData = Get-Content -Raw -LiteralPath "$Case/Host.json" | ConvertFrom-Json
    if ($hostData.exitCode -or $hostData.overlaps -or !$hostData.stable -or
        $hostData.head -cne $head -or $hostData.module -cne $binary) { throw "Failed or contaminated case in $Case" }
    $dir = "$Case/Profile/Saved/FastForwardProof"
    if (Get-ChildItem -LiteralPath "$Case/Profile" -File -Recurse -Filter '*.lumen') { throw 'Unexpected save' }
    if (Test-Path -LiteralPath "$dir/Failure.txt") { throw "Failed stage proof in $dir" }
    $result = (Get-Content -LiteralPath "$dir/Verified.txt" -Raw).Trim()
    # Shipping builds can omit the engine log. Verified.txt and Clock.csv
    # are still mandatory in each new isolated profile.
    if ((!$Windows -or (Test-Path -LiteralPath "$Case/Game.log")) -and (
        !(Select-String -LiteralPath "$Case/Game.log" -SimpleMatch $result -Quiet) -or
        (Select-String -LiteralPath "$Case/Game.log" -Pattern 'LUMEN_FAST_FAILED|Fatal error:|: Error:|Failed to compile Material' -Quiet))) {
        throw "Inspect $Case/Game.log"
    }
    $rows = Import-Csv -LiteralPath "$dir/Clock.csv"
    if ($rows.Count -ne 4 -or ($rows.point -join ',') -cne 'start,hour,stop,interrupt') { throw 'Incomplete endpoints' }
    $expected = & $reader $Seed $rows[2].tick $rows[3].tick
    if ($LASTEXITCODE -or ($expected -join "`n") -cne ((Get-Content "$dir/Clock.csv") -join "`n")) {
        throw "Native replay mismatch in $Case"
    }
    $images = foreach ($shot in 'Setup','Running','Summary','Returned') {
        $path = "$dir/$shot.png"
        $bitmap = [System.Drawing.Bitmap]::new($path)
        try {
            if ($bitmap.Width -ne 1920 -or $bitmap.Height -ne 1080) { throw "Wrong dimensions in $path" }
            $lit = 0
            for ($y = 0; $y -lt 1080; $y += 8) {
                for ($x = 0; $x -lt 1920; $x += 8) {
                    if ($bitmap.GetPixel($x,$y).G -gt 100) { ++$lit }
                }
            }
            if ($lit -lt 10) { throw "Empty frame in $path" }
        } finally {
            $bitmap.Dispose()
        }
        (Get-FileHash -LiteralPath $path).Hash
    }
    if (($images | Sort-Object -Unique).Count -ne 4) { throw "Repeated frame in $Case" }
    Read-FastClock $result $Seed $Speed
}

if ($Phase -eq 'Run') {
    $binary = (Get-FileHash -LiteralPath $module).Hash
    $binary | Out-File -FilePath "$folder/Module.sha256" -NoClobber
} else {
    $binary = Get-Content -LiteralPath "$folder/Module.sha256"
}
$results = foreach ($speed in $speeds) {
    foreach ($seed in $seeds) {
        $case = "$folder/$seed-$speed"
        if ($Phase -eq 'Run') { Invoke-FastCase $seed $speed $case | Out-Host }
        Test-FastCase $seed $speed $case
    }
}
$results | Export-Csv -LiteralPath "$folder/Results.csv" -UseQuotes Never
$results | Format-Table
if ($results | Where-Object { !$_.rateOK -or !$_.stopOK }) { throw 'Delivery miss. Keep every result for review.' }
