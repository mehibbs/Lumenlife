#requires -Version 7
param(
    [ValidatePattern('^[A-Za-z0-9_-]+$')]
    [string]$Tag = [guid]::NewGuid().ToString('N')
)
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
. "$PSScriptRoot/../NativeExport.ps1"
$root = (Resolve-Path "$PSScriptRoot/../..").Path
$baseline = '9d9700c0d2064f18b799a2eddd098f0e7513a37a'
$out = (New-Item -ItemType Directory -Path "$root/Saved/SaveCompatibility/$Tag").FullName
Write-Output "Save compatibility evidence in $out"

function Build-Clock([string]$Name, [string]$Source, [string]$Core, [switch]$Writer) {
    & $cl @flags /TC /std:c11 /c "/Fo$Name.obj" "$Source/$Core/LumenCore.c"
    if ($LASTEXITCODE) { throw "$Name native compilation failed" }
    $includes = '/Iinclude', "/I$Source/Tests/ShoreReplay", "/I$Source/Source/Lumenlife", "/I$Source/Source/ThirdParty/Lumen"
    if ($Writer) { $includes += '/DWRITE_REFERENCE' }
    & $cl @flags /std:c++17 /EHsc /W4 @includes "/Fo$Name-Clock.obj" "/Fe$Name.exe" "$PSScriptRoot/Clock.cpp" "$Name.obj" Crypt32.lib
    if ($LASTEXITCODE) { throw "$Name clock compilation failed" }
}

function Test-ManualSave([int[]]$Case, [switch]$Negative) {
    $key = $Case -join '-'
    $folder = (New-Item -ItemType Directory -Path $key).FullName
    $reference = (New-Item -ItemType Directory -Path "$folder/Reference").FullName
    Push-Location -LiteralPath $reference
    try {
        $identity = & "$out/Writer.exe" @Case
        if ($LASTEXITCODE -or $identity -cnotmatch '^\d+,\d+,\d+,\d+$') { throw "12.9 writer failed for $key" }
        $files = @(Get-ChildItem ReplayFixture -Recurse -File -Filter '*.lumen')
        if ($files.Count -ne 1) { throw "Expected one 12.9 manual save for $key" }
        $inputs = $files[0].FullName, 'Past.bin', 'Saved.bin', 'Future.bin'
        $hashes = foreach ($file in $inputs) { (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash }
        "$baseline,$identity,$($hashes -join ',')" | Add-Content -LiteralPath "$out/Actual.csv"
    } finally {
        Pop-Location
    }

    $profiles = if ($Negative) { 'Negative', 'Current' } else { 'Current' }
    foreach ($name in $profiles) {
        $profileDir = (New-Item -ItemType Directory -Path "$folder/$name").FullName
        $save = [IO.Path]::GetRelativePath($profileDir, $files[0].FullName)
        Push-Location -LiteralPath $profileDir
        try {
            if ($name -eq 'Negative') {
                & "$out/Reader.exe" $save negative 2> Negative.txt
                $code = $LASTEXITCODE
                $errorText = (Get-Content -Raw Negative.txt).Trim()
                if ($code -ne 2 -or $errorText -cne "tick=$($Case[2]) history byte=0") {
                    throw "Unexpected negative result for $key ($code) $errorText"
                }
                Write-Output "PASS rejected changed save origin and detected one-bit mismatch at $errorText"
            } else {
                & "$out/Reader.exe" $save
                if ($LASTEXITCODE) { throw "Cold restore failed for $key" }
                Write-Output "PASS seed,rule,tick,focus $identity"
            }
        } finally {
            Pop-Location
        }
    }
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
    $extra = 'Source/Lumenlife', 'Tests/ShoreReplay/Standalone.h'
    $oldCore = Export-NativeSource $root $baseline v129 -Extra $extra
    $env:INCLUDE = "$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB = "$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    $cl = "$vc/bin/Hostx64/x64/cl.exe"
    $flags = '/nologo','/O2','/cgthreads1','/fp:strict','/MD','/utf-8','/WX'
    $candidate = git -C $root rev-parse HEAD
    if ($LASTEXITCODE) { throw 'Cannot identify the current revision' }
    $changes = git -C $root status --porcelain -- LumenCore Source/ThirdParty/Lumen Tests/SaveCompatibility @extra
    if ($LASTEXITCODE) { throw 'Cannot check source status' }
    [ordered]@{
        baseline = $baseline
        candidate = $candidate
        localChanges = [bool]$changes
        msvc = $version
        sdk = $sdk
        flags = $flags
    } | ConvertTo-Json | Set-Content Build.json
    $headers = 'CoreMinimal', 'Containers/ChunkedArray', 'Misc/Base64', 'Misc/CommandLine', 'Misc/Parse',
               'Misc/Crc', 'Misc/FileHelper', 'Misc/Paths', 'HAL/FileManager'
    foreach ($header in $headers) {
        New-Item -ItemType File -Force -Path "include/$header.h" | Out-Null
    }
    Build-Clock Writer "$out/v129" $oldCore -Writer
    Build-Clock Reader $root LumenCore

    # Seed, rule, tick, focus. Zero picks the first living body at the save point.
    $cases = @(
        (306, 2, 11520, 73), (306, 2, 11520, 80), (306, 2, 14240, 140),
        (709, 3, 9440, 83), (709, 3, 9600, 108), (709, 3, 9600, 119), (709, 4, 9600, 91),
        (91932, 100, 9600, 0), (91638, 101, 9758, 0), (71038, 110, 9600, 0),
        (71038, 112, 9600, 0), (91638, 112, 11518, 0)
    )
    'revision,seed,rule,tick,focus,manualSha256,pastSha256,savedSha256,futureSha256' | Set-Content Actual.csv
    for ($i = 0; $i -lt $cases.Count; ++$i) {
        Test-ManualSave $cases[$i] -Negative:($i -eq $cases.Count - 1)
    }
    $expected = @(Get-Content -LiteralPath "$PSScriptRoot/Golden.csv")
    $actual = @(Get-Content -LiteralPath Actual.csv)
    if ($actual.Count -ne $cases.Count + 1 -or $actual.Count -ne $expected.Count) { throw 'Wrong golden row count' }
    for ($i = 0; $i -lt $expected.Count; ++$i) {
        if ($actual[$i] -cne $expected[$i]) { throw "12.9 digest mismatch on line $($i + 1) of Actual.csv" }
    }
    Write-Output "PASS $($cases.Count) golden manual saves, re-exports, rewind, return and continuation"
} finally {
    $env:INCLUDE = $oldInclude
    $env:LIB = $oldLib
    Pop-Location
}
