# Resolve each arm from its own Git tree, independently of the harness checkout.
function Get-NativeCoreFolder([string]$Root, [string]$Revision) {
    $entries = @(git -C $Root ls-tree -r --name-only $Revision -- Bridge/LumenCore.c LumenCore/LumenCore.c)
    if ($LASTEXITCODE -or $entries.Count -ne 1) {
        throw "Expected exactly one native core at $Revision"
    }
    return $entries[0].Split('/')[0]
}

# Seals compare both layouts so a move cannot hide a change. An export
# requests only the layout present at the selected revision.
function Get-NativeSourcePaths([string[]]$Folders = @('Bridge', 'LumenCore')) {
    foreach ($folder in $Folders) {
        "$folder/LumenCore.c"
        "$folder/Core"
        "$folder/*.inc"
    }
    'Source/ThirdParty/Lumen/*.h'
}

function Export-NativeSource {
    param(
        [string]$Root, [string]$Revision, [string]$Destination,
        [string[]]$Extra = @(), [string]$Archive, [switch]$LegacyInclude
    )
    $folder = Get-NativeCoreFolder $Root $Revision
    $paths = @(Get-NativeSourcePaths $folder) + $Extra
    $dest = (New-Item -ItemType Directory -Path $Destination).FullName
    if (!$Archive) { $Archive = "$dest.tar" }
    git -C $Root archive --format=tar "--output=$Archive" $Revision -- @paths
    if ($LASTEXITCODE) { throw "Cannot export native source at $Revision" }
    tar.exe -xf $Archive -C $dest
    if ($LASTEXITCODE) { throw "Cannot extract native source at $Revision" }

    if ($LegacyInclude -and $folder -eq 'LumenCore') {
        # Frozen readers include Bridge/LumenCore.c. Leave the exported tree
        # in place so relative includes in its public headers still resolve.
        New-Item -ItemType Directory -Path "$dest/Bridge" | Out-Null
        Set-Content -LiteralPath "$dest/Bridge/LumenCore.c" -Encoding ascii -Value '#include "../LumenCore/LumenCore.c"'
    }
    return $folder
}
