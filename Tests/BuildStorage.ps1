#requires -Version 7.0
$ErrorActionPreference = 'Stop'
$project = Split-Path $PSScriptRoot -Parent
. "$project/Scripts/BuildStorage.ps1"

$parent = [IO.Path]::GetFullPath((Join-Path $project 'Intermediate'))
$fixture = Join-Path $parent ('StorageTest-' + [guid]::NewGuid().ToString('N'))
$started = [datetime]::UtcNow.AddMinutes(-1)
$old = $started.AddDays(-8)
$tracked = $false

# Simulate Git's view of this isolated fixture without adding a worktree.
function git {
    if ($args[0] -ne '-C' -or $args[1] -ne $fixture) { throw 'Unexpected checkout' }
    $script:LASTEXITCODE = 0
    switch ($args[2]) {
        'worktree' { "worktree $project"; "worktree $fixture" }
        'ls-files' { if ($script:tracked) { 'tracked file' } }
        default { throw 'Unexpected Git command' }
    }
}

function New-TestOutput([string]$Relative) {
    $path = Join-Path $fixture $Relative
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($path))
    [IO.File]::WriteAllText($path, 'fixture')
    return $path
}

function Assert-Output([string]$Path, [bool]$Expected) {
    if ([IO.File]::Exists($Path) -ne $Expected) { throw "Unexpected output state for $Path" }
}

try {
    $pch = New-TestOutput 'Intermediate/Build/Win64/Editor/shared.pch'
    $obj = New-TestOutput 'Intermediate/Build/Win64/Game/new.obj'
    $previous = New-TestOutput 'Intermediate/Build/Win64/Game/previous.obj'
    [IO.File]::SetLastWriteTimeUtc($previous, $old)
    $symbols = New-TestOutput 'Intermediate/Build/Win64/Game/game.pdb'
    $package = New-TestOutput 'Saved/StagedBuilds/Windows/test.obj'
    Clear-LumenCompilerOutput $fixture $started
    Assert-Output $pch $true
    $null = New-TestOutput '.git'
    $tracked = $true
    Clear-LumenCompilerOutput $fixture $started
    Assert-Output $obj $true
    $tracked = $false
    Clear-LumenCompilerOutput $fixture $started
    Assert-Output $pch $false
    Assert-Output $obj $false
    foreach ($path in $previous,$symbols,$package) { Assert-Output $path $true }

    $frame = New-TestOutput 'Saved/Checks/run/Proof.png'
    $changed = New-TestOutput 'Saved/Checks/run/Changed.png'
    $nested = New-TestOutput 'Saved/Checks/run/Camera/Frame.png'
    $save = New-TestOutput 'Saved/Checks/run/Keep.sea'
    $ordinary = New-TestOutput 'Saved/Checks/normal/Proof.png'
    Register-LumenTemporaryCaptures $fixture 'run' $started
    $manifest = Join-Path $fixture 'Saved/Checks/run/TemporaryProof.csv'
    Assert-Output $manifest $true
    $later = New-TestOutput 'Saved/Checks/run/Later.png'
    [IO.File]::AppendAllText($changed, 'replaced')
    foreach ($path in $frame,$changed,$later,$nested,$ordinary) { [IO.File]::SetLastWriteTimeUtc($path, $old) }
    Clear-LumenTemporaryCaptures $fixture
    Assert-Output $frame $true
    [IO.File]::SetLastWriteTimeUtc($manifest, $old)
    $keep = New-TestOutput 'Saved/Checks/run/.keep'
    Clear-LumenTemporaryCaptures $fixture
    Assert-Output $frame $true
    Remove-Item -LiteralPath $keep
    $tracked = $true
    Clear-LumenTemporaryCaptures $fixture
    Assert-Output $frame $true
    $tracked = $false
    Clear-LumenTemporaryCaptures $fixture
    Clear-LumenTemporaryCaptures $fixture
    Assert-Output $frame $false
    Assert-Output $manifest $false
    foreach ($path in $changed,$nested,$save,$ordinary,$later) { Assert-Output $path $true }
    Show-LumenBuildSpace $fixture
    Write-Host 'PASS build storage and capture retention'
} finally {
    if (Test-Path -LiteralPath $fixture) {
        $resolved = (Resolve-Path -LiteralPath $fixture).Path
        if ($resolved -ne $fixture -or [IO.Path]::GetDirectoryName($resolved) -ne $parent) { throw 'Unexpected test path' }
        Remove-Item -LiteralPath $resolved -Recurse -Force
    }
}
