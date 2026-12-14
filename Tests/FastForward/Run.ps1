#requires -Version 7
# Unit and Check use no timers. Check builds both probes under a fresh Tag.
# Reuse that Tag for historical Verify and the separate exclusive Measure
# and Hour phases. Measure runs eight rounds. Hour runs one paced hour per
# sea. Run with Speed 100 first. Request 300 separately on the same build.
[CmdletBinding()]
param(
    [ValidateSet('Unit','Check','Verify','Measure','Hour')][string]$Phase = 'Check',
    [ValidateSet(100,300)][int]$Speed = 100,
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag = "Run-$([guid]::NewGuid().ToString('N').Substring(0,10))"
)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot/../Performance97/Session.ps1"
. "$PSScriptRoot/../Performance100/FramesSession.ps1"
$folder = "$root/Saved/FastForward/$Tag"
$head = git -C $root rev-parse HEAD
if ($LASTEXITCODE) { throw 'Missing source revision' }
$changes = git -C $root status --porcelain -- Bridge Source Tests/FastForward Tests/Performance100 Tests/Performance97/Session.ps1 Tests/ShoreReplay
if ($LASTEXITCODE) { throw 'Cannot check native inputs' }

function Test-FastForwardOverlap([int]$Own = 0) {
    if (Test-FrameOverlap $Own) { return $true }
    $names = 'FastTrace','FastCheck','Bench112','Live112','Clock107','Replay','TasteReplay','MealField','TasteCore'
    return @(Get-Process -Name $names -ErrorAction SilentlyContinue | Where-Object Id -ne $Own).Count -gt 0
}

if ($Phase -in 'Verify','Measure','Hour') {
    $build = Get-Content -LiteralPath "$folder/Build.json" -Raw | ConvertFrom-Json
    if ($changes -or $build.dirty -or $build.head -cne $head) { throw 'Rebuild the probe from the tested revision' }
    foreach ($mode in 'Trace','Check') {
        if ((Get-FileHash -LiteralPath "$folder/Fast$mode.exe").Hash -cne $build.$mode) {
            throw "Changed $mode executable"
        }
    }
    if ($Phase -eq 'Verify') {
        $verify = New-Item -ItemType Directory -Path "$folder/Verify"
        Push-Location -LiteralPath $verify.FullName
        try {
            foreach ($mode in 'Trace','Check') {
                & "$folder/Fast$mode.exe" $mode Verify | Tee-Object -FilePath "$mode.log"
                if ($LASTEXITCODE) { throw "Historical $mode failed" }
            }
        } finally {
            Pop-Location
        }
        return
    }

    # Measurements never compile. Preserve partial output or contaminated
    # attempts in separate directories for review before any repeat.
    if (Test-FastForwardOverlap) { throw 'Competing job active' }
    $trial = New-Item -ItemType Directory -Path "$folder/$Phase-$Speed-$([guid]::NewGuid().ToString('N').Substring(0,8))"
    Write-Output "Native $Phase $Speed in $($trial.FullName)"
    $power = & powercfg.exe /GetActiveScheme
    if ($LASTEXITCODE -or !$power) { throw 'Cannot read power plan' }
    Get-Process | Select-Object ProcessName,Id,CPU | Export-Csv -LiteralPath "$trial/Before.csv"
    $job = Start-Process -FilePath "$folder/FastCheck.exe" -WorkingDirectory $trial.FullName -WindowStyle Hidden -PassThru `
        -ArgumentList $Phase,$Speed -RedirectStandardOutput "$trial/Output.csv" -RedirectStandardError "$trial/Error.log"
    $peak = 0
    $overlap = 0
    while (!$job.WaitForExit(1000)) {
        $job.Refresh()
        if (!$job.HasExited) { $peak = [math]::Max([long]$peak, $job.PeakWorkingSet64) }
        if (Test-FastForwardOverlap $job.Id) { ++$overlap }
    }
    $job.WaitForExit()
    $stable = ((& powercfg.exe /GetActiveScheme) -ceq $power)
    [ordered]@{
        head = $head
        binary = $build.Check
        os = [Environment]::OSVersion.VersionString
        cpu = $env:PROCESSOR_IDENTIFIER
        power = $power
        powerStable = $stable
        overlaps = $overlap
        peakWorkingSet = $peak
        exitCode = $job.ExitCode
    } | ConvertTo-Json | Set-Content -LiteralPath "$trial/Host.json"
    if ($job.ExitCode -or !$stable -or $overlap) { throw "Review failed or contaminated run in $trial" }
    $rows = Import-Csv -LiteralPath "$trial/Output.csv"
    $expected = if ($Phase -eq 'Hour') { 2 } else { 64 }
    if ($rows.Count -ne $expected) { throw 'Incomplete native probe' }
    $paced = $rows | Where-Object layer -eq paced
    $paced | Format-Table seed,rule,round,requestedX,achievedX,p95PollGapUs,maxSliceUs
    foreach ($row in $paced) {
        $ticks = [int]$row.last - [int]$row.first
        $actual = 1000000.0 * $ticks / (16 * [double]$row.elapsedUs)
        if ([math]::Abs($actual / $Speed - 1) -gt 0.01) {
            Write-Warning "Outside 1% at $Speed in sea $($row.seed), round $($row.round)"
        }
    }
    return
}

$run = New-Item -ItemType Directory -Path $folder
$pf = [Environment]::GetFolderPath('ProgramFilesX86')
$vs = & "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) { throw 'Install MSVC Desktop C++' }
$version = (Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
$vc = "$vs/VC/Tools/MSVC/$version"
$kits = "$pf/Windows Kits/10"
$sdk = Get-ChildItem "$kits/Include" -Directory | Where-Object { Test-Path "$($_.FullName)/ucrt/stdio.h" } |
    Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1 -ExpandProperty Name
if (!$sdk) { throw 'Install a Windows SDK' }
$oldInclude = $env:INCLUDE
$oldLib = $env:LIB
Push-Location -LiteralPath $run.FullName
try {
    $env:INCLUDE = "$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB = "$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    $compiler = "$vc/bin/Hostx64/x64/cl.exe"
    $common = '/nologo','/O2','/cgthreads1','/fp:strict','/MD','/utf-8','/WX'
    $cpp = '/std:c++17','/EHsc','/W4'
    Write-Output "MSVC $version, Windows SDK $sdk, $($run.FullName)"
    & $compiler @common @cpp /FeScheduler.exe "$PSScriptRoot/Scheduler.cpp"
    if ($LASTEXITCODE) { throw 'Scheduler compilation failed' }
    & ./Scheduler.exe | Tee-Object -FilePath Scheduler.log
    if ($LASTEXITCODE) { throw 'Scheduler check failed' }
    if ($Phase -eq 'Unit') { return }

    foreach ($name in 'CoreMinimal','Containers/ChunkedArray','Misc/Base64','Misc/CommandLine','Misc/Parse','Misc/Crc','Misc/FileHelper','Misc/Paths','HAL/FileManager') {
        New-Item -ItemType File -Force -Path "include/$name.h" | Out-Null
    }
    & $compiler @common @cpp /c /Iinclude "/I$root/Source/ThirdParty/Lumen" "/I$root/Source/Lumenlife" "$PSScriptRoot/Probe.cpp"
    if ($LASTEXITCODE) { throw 'Clock compilation failed' }

    # Only the separate decision check sees these hooks. Keep the native
    # throughput binary and every tracked source free of instrumentation.
    foreach ($dir in 'Bridge','Bridge/Core','Source/ThirdParty/Lumen') {
        New-Item -ItemType Directory -Force -Path "Trace/$dir" | Out-Null
        Get-ChildItem -File -LiteralPath "$root/$dir" | Where-Object Extension -In '.c','.inc','.h' |
            Copy-Item -Destination "Trace/$dir"
    }
    $engine = "$($run.FullName)/Trace/Bridge/Core/engine.c"
    Edit-Once $engine 's.tick++;night=darkness();zone_step();' @'
s.tick++;
  if (activeContext == live100_world)
    live100_totals.ticks++;
  night=darkness();
  zone_step();
'@
    Edit-Once $engine 'decide(a);' @'
decide(a);
    if (activeContext == live100_world)
      live100_choice(&live100_totals, s.tick, a->id, (uint)a->neural[0]);
'@
    foreach ($mode in 'Trace','Check') {
        $source = if ($mode -eq 'Trace') { "$($run.FullName)/Trace" } else { $root }
        & $compiler @common /TC /std:c11 "/I$source" "/FeFast$mode.exe" "$root/Tests/Performance100/LiveCore.c" /link Probe.obj Crypt32.lib
        if ($LASTEXITCODE) { throw "Native $mode compilation failed" }
        & "./Fast$mode.exe" $mode | Tee-Object -FilePath "$mode.log"
        if ($LASTEXITCODE) { throw "$mode failed" }
    }
    [ordered]@{
        head = $head
        dirty = [bool]$changes
        msvc = $version
        sdk = $sdk
        flags = $common + $cpp
        Trace = (Get-FileHash FastTrace.exe).Hash
        Check = (Get-FileHash FastCheck.exe).Hash
    } | ConvertTo-Json | Set-Content -LiteralPath Build.json
} finally {
    $env:INCLUDE = $oldInclude
    $env:LIB = $oldLib
    Pop-Location
}
