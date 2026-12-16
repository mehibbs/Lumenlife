# Called only after successful build steps. Never follow junctions into other outputs.
function Test-LumenOutputDirectory([string]$Root, [string]$Relative) {
    $path = $Root
    foreach ($part in $Relative.Split('/')) {
        $path = Join-Path $path $part
        $directory = [IO.DirectoryInfo]::new($path)
        if (!$directory.Exists -or ($directory.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
            return $false
        }
    }
    return $true
}

function Get-LumenOutputFiles([string]$Folder, [switch]$Recurse) {
    $options = [IO.EnumerationOptions]::new()
    $options.AttributesToSkip = [IO.FileAttributes]::ReparsePoint
    $options.RecurseSubdirectories = $Recurse
    $options.IgnoreInaccessible = $false
    [IO.DirectoryInfo]::new($Folder).EnumerateFiles('*', $options)
}

function Clear-LumenCompilerOutput([string]$Root, [datetime]$StartedUtc) {
    # Leave the primary checkout, standalone exports and previous builds alone.
    if (!(Test-Path -LiteralPath "$Root/.git" -PathType Leaf)) { return }
    $trees = @(git -C $Root worktree list --porcelain | Where-Object { $_ -like 'worktree *' } |
        ForEach-Object { [IO.Path]::GetFullPath($_.Substring(9)) })
    if ($LASTEXITCODE -or $trees[0] -eq $Root -or $Root -notin $trees) { return }
    $relative = 'Intermediate/Build/Win64'
    if (!(Test-LumenOutputDirectory $Root $relative)) { return }
    $tracked = git -C $Root ls-files -- $relative
    if ($LASTEXITCODE -or $tracked) { return }
    $folder = [IO.Path]::GetFullPath((Join-Path $Root $relative))
    $bytes = 0L
    foreach ($file in Get-LumenOutputFiles $folder -Recurse) {
        if ($file.Extension -notin '.pch','.obj' -or $file.LastWriteTimeUtc -lt $StartedUtc) { continue }
        if (!$file.FullName.StartsWith($folder + [IO.Path]::DirectorySeparatorChar)) { throw 'Invalid compiler path' }
        $bytes += $file.Length
        Remove-Item -LiteralPath $file.FullName -ErrorAction Stop
    }
    if ($bytes) { Write-Host ('Cleared {0:N2} GiB of worktree compiler output.' -f ($bytes / 1GB)) }
}

function Register-LumenTemporaryCaptures([string]$Root, [string]$Tag, [datetime]$StartedUtc) {
    if ($Tag -notmatch '^[a-zA-Z0-9_-]+$' -or !(Test-LumenOutputDirectory $Root "Saved/Checks/$Tag")) { return }
    $folder = Join-Path $Root "Saved/Checks/$Tag"
    $frames = foreach ($file in Get-LumenOutputFiles $folder) {
        if ($file.Extension -eq '.png' -and $file.LastWriteTimeUtc -ge $StartedUtc) {
            [pscustomobject]@{ Name = $file.Name; SHA256 = (Get-FileHash -LiteralPath $file.FullName).Hash }
        }
    }
    if ($frames) {
        $frames | Export-Csv -LiteralPath "$folder/TemporaryProof.csv" -NoClobber -NoTypeInformation
    }
}

function Clear-LumenTemporaryCaptures([string]$Root) {
    if (!(Test-LumenOutputDirectory $Root 'Saved/Checks')) { return }
    $cutoff = [datetime]::UtcNow.AddDays(-7)
    foreach ($run in Get-ChildItem -LiteralPath "$Root/Saved/Checks" -Directory) {
        if ($run.Name -notmatch '^[a-zA-Z0-9_-]+$' -or ($run.Attributes -band [IO.FileAttributes]::ReparsePoint)) { continue }
        $manifest = [IO.FileInfo]::new((Join-Path $run.FullName 'TemporaryProof.csv'))
        if (!$manifest.Exists -or $manifest.LastWriteTimeUtc -gt $cutoff -or
            ($manifest.Attributes -band [IO.FileAttributes]::ReparsePoint)) { continue }
        if (Test-Path -LiteralPath (Join-Path $run.FullName '.keep')) { continue }
        $tracked = git -C $Root ls-files -- "Saved/Checks/$($run.Name)"
        if ($LASTEXITCODE -or $tracked) { continue }
        # Only direct children are eligible. Never use a manifest value as a path.
        $expected = @{}
        foreach ($row in Import-Csv -LiteralPath $manifest.FullName) {
            if ($row.SHA256 -match '^[0-9a-f]{64}$') { $expected[$row.Name] = $row.SHA256 }
        }
        foreach ($file in Get-LumenOutputFiles $run.FullName) {
            if ($file.Extension -ne '.png' -or !$expected.ContainsKey($file.Name) -or
                $file.LastWriteTimeUtc -gt $cutoff) { continue }
            if ((Get-FileHash -LiteralPath $file.FullName).Hash -eq $expected[$file.Name]) {
                Remove-Item -LiteralPath $file.FullName -ErrorAction Stop
            }
        }
        Remove-Item -LiteralPath $manifest.FullName -ErrorAction Stop
    }
}

function Show-LumenBuildSpace([string]$Root) {
    $drive = [IO.DriveInfo]::new([IO.Path]::GetPathRoot($Root))
    Write-Host ('Build drive has {0:N1} GiB free.' -f ($drive.AvailableFreeSpace / 1GB))
    if ($drive.AvailableFreeSpace -lt 50GB) {
        Write-Warning 'Below 50 GiB free. Review finished worktrees and test output before packaging again.'
    }
}
