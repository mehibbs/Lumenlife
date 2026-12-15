#requires -Version 7.0
[CmdletBinding()]
param([switch]$ReadOnly)
$ErrorActionPreference = 'Stop'
$root = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
. "$root/Scripts/CChecks/Tools.ps1"
$pin = Import-PowerShellDataFile "$root/Scripts/CChecks/LLVM.psd1"
$llvm = "$root/Saved/CChecks/$($pin.Version)"

function Assert-Rejected([scriptblock]$Action, $Reason) {
    try {
        & $Action 2>&1 | Out-Null
    } catch {
        if ($_.Exception.Message -notmatch $Reason) { throw }
        return
    }
    throw "Expected failure matching $Reason"
}

function Assert-Unchanged($Path, $Hash) {
    if ((Get-FileHash -LiteralPath $Path).Hash -ne $Hash) { throw "Unexpected write to $Path" }
}

$example = @{ PublishedUtc = '2025-01-01T01:02:03Z'; AssetUpdatedUtc = '2025-01-02T01:02:03Z' }
$boundary = [DateTimeOffset]'2025-01-09T01:02:03Z'
Assert-ReleaseAge $example $boundary
Assert-Rejected { Assert-ReleaseAge $example $boundary.AddTicks(-1) } 'seven full days'
foreach ($field in 'PublishedUtc', 'AssetUpdatedUtc') {
    foreach ($bad in '', '2025-02-31T00:00:00Z', '2025-01-01', '2025-01-01T00:00:00+01:00') {
        $copy = $example.Clone()
        $copy[$field] = $bad
        Assert-Rejected { Assert-ReleaseAge $copy $boundary } 'Invalid LLVM UTC'
    }
    foreach ($date in '2025-01-02T01:02:04Z', '2026-01-01T00:00:00Z') {
        $copy = $example.Clone()
        $copy[$field] = $date
        Assert-Rejected { Assert-ReleaseAge $copy $boundary } 'seven full days'
    }
}
Assert-LLVMTools $llvm $pin
Assert-Rejected { Assert-LLVMTools "$llvm/missing" $pin } 'Missing .*clang-format'
foreach ($field in 'FormatHash', 'TidyHash') {
    $copy = $pin.Clone()
    $copy[$field] = '0' * 64
    Assert-Rejected { Assert-LLVMTools $llvm $copy } 'SHA-256 mismatch'
}
$copy = $pin.Clone()
$copy.Version = '0.0.0'
Assert-Rejected { Assert-LLVMTools $llvm $copy } 'Expected LLVM 0.0.0'
Write-Output 'PASS UTC boundary, invalid dates, missing tools, both binary pins and version'
if ($ReadOnly) { return }

# A separate scratch repository lets us exercise real Git hunks and partial staging.
if ($env:GIT_DIR -or $env:GIT_WORK_TREE -or $env:GIT_INDEX_FILE) { throw 'Run outside Git hooks' }
$scratch = (New-Item -ItemType Directory -Path "$root/Saved/CChecks/test-$([guid]::NewGuid())").FullName
Write-Output "Scratch checkout $scratch"
$pilot = 'LumenCore/Core/growth.h'
$protected = 'LumenCore/Core/brain.h', 'LumenCore/Core/engine.c'
$other = 'LumenCore/Core/signals.h'
$header = (Get-FileHash "$root/$pilot").Hash
Push-Location -LiteralPath $scratch
try {
    foreach ($dir in 'Scripts','LumenCore','Source/ThirdParty/Lumen','Tests/BlueprintField','Saved/CChecks') {
        New-Item -ItemType Directory -Path $dir -Force | Out-Null
    }
    Copy-Item "$root/Scripts/CChecks.ps1" Scripts
    Copy-Item "$root/Scripts/CChecks" Scripts -Recurse
    Copy-Item "$root/LumenCore/Core" LumenCore -Recurse
    Copy-Item "$root/LumenCore/*.inc","$root/LumenCore/LumenCore.c" LumenCore
    Copy-Item "$root/Source/ThirdParty/Lumen/*.h" Source/ThirdParty/Lumen
    Copy-Item "$root/Tests/Probe.c","$root/Tests/Lab.h" Tests
    Copy-Item "$root/Tests/BlueprintField/*.h","$root/Tests/BlueprintField/Reader.c" Tests/BlueprintField
    Assert-Rejected { ./Scripts/CChecks.ps1 -Apply -WholeFile '../outside.c' } 'exact opted-in'
    Assert-Rejected { ./Scripts/CChecks/Install.ps1 -Archive $pilot } 'SHA-256 mismatch'
    # Invalid executables must be rejected by digest before even --version.
    $badBin = New-Item -ItemType Directory -Path 'invalid/bin'
    Set-Content "$badBin/clang-format.exe" 'invalid'
    Set-Content "$badBin/clang-tidy.exe" 'invalid'
    Assert-Rejected { Assert-LLVMTools 'invalid' $pin } 'SHA-256 mismatch.*clang-format'
    Copy-Item "$llvm/bin/clang-format.exe" $badBin -Force
    Assert-Rejected { Assert-LLVMTools 'invalid' $pin } 'SHA-256 mismatch.*clang-tidy'
    Copy-Item $llvm Saved/CChecks -Recurse
    git init --quiet
    if ($LASTEXITCODE) { throw 'Scratch repository init failed' }
    git config --local core.autocrlf false
    if ($LASTEXITCODE) { throw 'Scratch line-ending setup failed' }
    git add -- $pilot $other @protected
    if ($LASTEXITCODE) { throw 'Scratch staging failed' }
    git -c user.name=CChecks -c user.email=cchecks@users.noreply.github.com commit -qm 'Scratch formatting inputs'
    if ($LASTEXITCODE) { throw 'Scratch commit failed' }

    foreach ($file in @($pilot) + $protected) {
        ./Scripts/CChecks.ps1 -Apply -WholeFile $file
    }
    $formatted = (Get-FileHash $pilot).Hash
    Write-Output "Pilot SHA-256 $formatted"
    ./Scripts/CChecks.ps1 -Apply
    Assert-Unchanged $pilot $formatted
    ./Scripts/CChecks.ps1
    Assert-Unchanged $pilot $formatted
    Add-Content $other 'int  unrelated;'
    $unrelated = (Get-FileHash $other).Hash
    $macro = "#include <stdlib.h>`n#include <assert.h>`n#define TEST(x)  ((x)+1)"
    Add-Content $pilot "$macro`nint  changed;"
    $edited = (Get-FileHash $pilot).Hash
    Assert-Rejected { ./Scripts/CChecks.ps1 } 'clang-format failed'
    Assert-Rejected { ./Scripts/CChecks.ps1 -Apply -WholeFile $pilot } 'clean file'
    Assert-Unchanged $pilot $edited
    ./Scripts/CChecks.ps1 -Apply
    $text = (Get-Content $pilot -Raw).Replace("`r`n", "`n")
    if (!$text.Contains("$macro`nint changed;")) { throw 'Edit, include order or macro mismatch' }
    $second = (Get-FileHash $pilot).Hash
    ./Scripts/CChecks.ps1 -Apply
    Assert-Unchanged $pilot $second
    Assert-Unchanged $other $unrelated
    git add -- $pilot
    if ($LASTEXITCODE) { throw 'Partial staging failed' }
    Add-Content $pilot 'int  unstaged;'
    $mixed = (Get-FileHash $pilot).Hash
    Assert-Rejected { ./Scripts/CChecks.ps1 -Apply } 'Staged changes'
    Assert-Unchanged $pilot $mixed
    Assert-Unchanged "$root/$pilot" $header
    # Leave an unrelated nonconforming line in the baseline, well away from
    # the next edit. A whole-file rewrite would also change this declaration.
    git -c user.name=CChecks -c user.email=cchecks@users.noreply.github.com commit -qam 'Scratch unstaged test baseline'
    if ($LASTEXITCODE) { throw 'Scratch commit failed' }
    Add-Content $pilot "`n`nint  new_edit;"
    ./Scripts/CChecks.ps1 -Apply
    if ((Get-Content $pilot -Raw) -notmatch 'int  unstaged;\s+int new_edit;') { throw 'Expected hunk-only formatting' }

    Set-Content $pilot $text -NoNewline
    Add-Content LumenCore/LumenCore.c 'void bad_fill(char *p) { memset(p, 1000, 20); }'
    $report = Join-Path $scratch 'negative.log'
    Assert-Rejected { ./Scripts/CChecks.ps1 2>&1 | Tee-Object $report } 'clang-tidy failed in LumenCore/LumenCore.c'
    if (!(Select-String -LiteralPath $report -SimpleMatch 'bugprone-suspicious-memset-usage,-warnings-as-errors')) {
        throw 'Expected an enforced clang-tidy finding'
    }
    Write-Output 'PASS bad archive, real core and labs, read-only checks, enforcement, scope, staging and idempotence'
} finally {
    Pop-Location
}
