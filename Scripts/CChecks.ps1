#requires -Version 7.0
[CmdletBinding()]
param([switch]$Apply, [string]$WholeFile)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$rules = "$PSScriptRoot/CChecks"
. "$rules/Tools.ps1"
$pin = Import-PowerShellDataFile "$rules/LLVM.psd1"
$llvm = "$root/Saved/CChecks/$($pin.Version)"

# Admit individual files only after checking for source-sensitive probes.
$files = @('LumenCore/Core/growth.h', 'LumenCore/Core/brain.h', 'LumenCore/Core/engine.c')
if ($PSBoundParameters.ContainsKey('WholeFile')) {
    if (!$Apply -or $WholeFile -cnotin $files) { throw 'WholeFile requires -Apply and an exact opted-in path' }
    $files = @($WholeFile)
}

function Get-EditRanges($File) {
    # A range can expand to the surrounding statement, including a staged edit.
    $staged = git diff --cached --no-ext-diff --name-only -- $File
    if ($LASTEXITCODE) { throw 'Cannot read the index' }
    if ($staged) { throw "Staged changes in $File. Commit or unstage the file first." }
    $diff = git diff --no-color --no-ext-diff --no-textconv --unified=0 --inter-hunk-context=0 -- $File
    if ($LASTEXITCODE) { throw "Cannot read edits in $File" }
    if ($WholeFile -and $diff) { throw "WholeFile requires a clean file. Review edits in $File first." }
    foreach ($line in $diff) {
        if ($line -match '^@@ -\d+(?:,\d+)? \+(\d+)(?:,(\d+))? @@') {
            $first = [int]$Matches[1]
            $count = if ($Matches[2]) { [int]$Matches[2] } else { 1 }
            if ($count) { "--lines=${first}:$($first + $count - 1)" }
        }
    }
}

function Invoke-ContextChecks {
    $tidy = "$llvm/bin/clang-tidy.exe"
    $config = "--config-file=$rules/.clang-tidy"
    Assert-ToolHash $tidy $pin.TidyHash
    & $tidy $config --verify-config
    if ($LASTEXITCODE) { throw 'Invalid clang-tidy rules' }

    # BuildCore, Intelligence and BlueprintField use C11 /O2 /fp:strict /MD.
    # Clang discovers MSVC and the Windows SDK. LL_DESKTOP and LL_LAB are
    # defined by the real sources, before they include the internal headers.
    $flags = '-xc', '-std=c11', '-O2', '-ffp-model=strict', '-fms-runtime-lib=dll'
    $units = [ordered]@{
        'LumenCore/LumenCore.c' = @()
        'Tests/Probe.c' = @()
        'Tests/BlueprintField/Reader.c' = @('-I.')
    }
    foreach ($unit in $units.Keys) {
        Write-Output "Checking $unit"
        $arguments = $flags + $units[$unit]
        Assert-ToolHash $tidy $pin.TidyHash
        & $tidy $config $unit -- @arguments
        if ($LASTEXITCODE) { throw "clang-tidy failed in $unit" }
    }
}

Push-Location -LiteralPath $root
try {
    Assert-LLVMTools $llvm $pin
    $format = "$llvm/bin/clang-format.exe"
    $style = "--style=file:$rules/.clang-format"
    foreach ($file in $files) {
        $tracked = git ls-files --error-unmatch -- $file
        if ($LASTEXITCODE -or $tracked -cne $file) { throw "Expected tracked file $file" }
        $path = $root
        foreach ($part in $file.Split('/')) {
            $path = Join-Path $path $part
            $item = Get-Item -LiteralPath $path
            if ($item.LinkType) { throw "Refusing linked path $($item.FullName)" }
        }
        if ($Apply) {
            $ranges = @(Get-EditRanges $file)
            if (!$WholeFile -and !$ranges.Count) { continue }
            Write-Output "Formatting $file"
            $options = @('-i') + $ranges
        } else {
            $options = '--dry-run', '--Werror', '--ferror-limit=5'
        }
        Assert-ToolHash $format $pin.FormatHash
        & $format $style --fail-on-incomplete-format @options $file
        if ($LASTEXITCODE) { throw "clang-format failed for $file" }
    }
    if (!$Apply) { Invoke-ContextChecks }
} finally {
    Pop-Location
}
