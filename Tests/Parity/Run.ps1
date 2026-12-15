#requires -Version 7
[CmdletBinding()]
param(
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag = [guid]::NewGuid().ToString('N'),
    [switch]$Reference
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot/../..").Path
$baseline = '9d9700c0d2064f18b799a2eddd098f0e7513a37a'
$out = (New-Item -ItemType Directory -Path "$root/Saved/Parity/$Tag").FullName
Write-Output "Parity evidence in $out"

function Confirm-Golden {
    $expected = @(Get-Content -LiteralPath "$PSScriptRoot/Golden.csv")
    $actual = @(Get-Content -LiteralPath 'Actual.csv')
    if (!$actual -or !$actual[0].Equals($expected[0])) { throw 'Missing or changed parity header' }
    $columns = $expected[0].Split(',')
    for ($i = 1; $i -lt $expected.Count; ++$i) {
        if ($i -lt $actual.Count -and $actual[$i].Equals($expected[$i])) { continue }
        $row = $expected[$i].Split(',')
        $key = "seed=$($row[0]) rule=$($row[1]) tick=$($row[2])"
        if (!$actual[$i]) { throw "Missing row at $key" }
        $values = $actual[$i].Split(',')
        for ($j = 0; $j -lt $columns.Count; ++$j) {
            if ($row[$j] -cne $values[$j]) {
                throw "$key $($columns[$j]) expected=$($row[$j]) actual=$($values[$j])"
            }
        }
        throw "Extra fields at $key"
    }
    if ($actual.Count -ne $expected.Count) { throw 'Extra parity rows' }
    "PASS $($actual.Count - 1) golden checkpoints, live bytes, restore, replay and raw continuation"
}

if ($env:CL -or $env:_CL_ -or $env:LINK -or $env:_LINK_) { throw 'Clear compiler and linker option overrides' }
$pf = [Environment]::GetFolderPath('ProgramFilesX86')
$finder = "$pf/Microsoft Visual Studio/Installer/vswhere.exe"
$vs = & $finder -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) { throw 'Install MSVC Desktop C++ tools' }
$version = (Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
$vc = "$vs/VC/Tools/MSVC/$version"
$kits = "$pf/Windows Kits/10"
$sdk = Get-ChildItem "$kits/Include" -Directory | Where-Object { Test-Path "$($_.FullName)/ucrt/stdio.h" } |
    Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1 -ExpandProperty Name
if (!$sdk) { throw 'Install a Windows SDK' }
$oldInclude = $env:INCLUDE
$oldLib = $env:LIB
Push-Location -LiteralPath $out
try {
    # Only historical paths are fixed. The candidate uses the current project layout.
    $frozen = (New-Item -ItemType Directory -Path 'v129').FullName
    git -C $root archive --format=tar "--output=$out/Native.tar" $baseline -- Bridge/Core Bridge/LumenCore.c 'Bridge/*.inc' 'Source/ThirdParty/Lumen/*.h'
    if ($LASTEXITCODE) { throw "The local Git history must include v12.9 ($baseline)" }
    tar.exe -xf Native.tar -C $frozen
    if ($LASTEXITCODE) { throw 'Cannot unpack the 12.9 core' }
    $source = if ($Reference) { $frozen } else { $root }
    $core = if (Test-Path "$source/LumenCore/LumenCore.c") { 'LumenCore' } else { 'Bridge' }
    $env:INCLUDE = "$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB = "$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    $cl = "$vc/bin/Hostx64/x64/cl.exe"
    $flags = '/nologo','/TC','/std:c11','/O2','/fp:strict','/MD','/utf-8','/WX'
    $candidate = if ($Reference) { $baseline } else { git -C $root rev-parse HEAD }
    $changes = git -C $root status --porcelain -- $core Source/ThirdParty/Lumen Tests/Parity
    if ($LASTEXITCODE) { throw 'Cannot check working tree state' }
    [ordered]@{
        baseline = $baseline
        candidate = $candidate
        localChanges = [bool]$changes
        source = $core
        referenceOnly = $Reference.IsPresent
        msvc = $version
        sdk = $sdk
        flags = $flags
    } | ConvertTo-Json | Set-Content Build.json
    Write-Output "MSVC $version x64 SDK $sdk $flags"
    & $cl @flags /c /Zl /FoSimulation.obj "$source/$core/LumenCore.c"
    if ($LASTEXITCODE) { throw 'Core compilation failed' }
    & $cl @flags /LD "/I$source/Source/ThirdParty/Lumen" "$PSScriptRoot/Candidate.c" /FeCandidate.dll /link Simulation.obj bcrypt.lib
    if ($LASTEXITCODE) { throw 'Test adapter compilation failed' }
    & $cl @flags "/I$frozen/Bridge" "$PSScriptRoot/Parity.c" /FeParity.exe /link Candidate.lib
    if ($LASTEXITCODE) { throw '12.9 reader compilation failed' }

    # Prove that one flipped bit is caught by the ordinary byte comparator.
    $PSNativeCommandUseErrorActionPreference = $false
    & ./Parity.exe negative 1> Negative.csv 2> Negative.txt
    $code = $LASTEXITCODE
    $diagnosis = Get-Content -Raw Negative.txt
    if ($code -ne 2 -or $diagnosis -cnotmatch 'seed=91638 rule=3 tick=7 live byte=\d+ .*slot=0 .*hiddenTrace\+0') {
        throw "Expected a one-bit trace mismatch, got exit $code $diagnosis"
    }
    Write-Output "PASS negative $($diagnosis.Trim())"
    & ./Parity.exe 1> Actual.csv 2> Error.txt
    if ($LASTEXITCODE) { throw "Native comparison failed ($LASTEXITCODE) $(Get-Content -Raw Error.txt)" }
    Confirm-Golden | Tee-Object -FilePath Result.txt
} finally {
    $env:INCLUDE = $oldInclude
    $env:LIB = $oldLib
    Pop-Location
}
