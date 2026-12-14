#requires -Version 7
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Run,
    [Parameter(Mandatory)][string]$Out,
    [ValidateSet('12.8','12.9')][string]$CurrentVersion = '12.9'
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot/../..").Path
$destination = New-Item -ItemType Directory -Path $Out
$records = @()
foreach ($name in 'Prior','Current') {
    $gallery = @(Get-ChildItem -LiteralPath "$Run/$name/Saved/Gallery" -Directory)
    if ($gallery.Count -ne 1) { throw "Missing $name gallery" }
    $folder = $gallery[0].FullName
    if ($name -eq 'Prior') { $reference = $folder }
    $rows = @(Import-Csv -LiteralPath "$folder/Gallery.csv")
    & "$root/Scripts/CheckGallery.ps1" -Gallery $folder -Reference $reference -Width $rows[0].width -Height $rows[0].height
    $copy = New-Item -ItemType Directory -Path "$destination/$name"
    for ($index = 0; $index -lt $rows.Count; ++$index) {
        $row = $rows[$index]
        $leaf = '{0:D2}-{1}.png' -f $index,$row.frame
        Copy-Item -LiteralPath "$folder/$leaf" -Destination $copy
        if ($name -eq 'Prior') {
            $records += [ordered]@{frame=$row.frame;seed=$row.seed;tick=$row.tick;focus=$row.focus
                world=$row.world;tide=$row.tide;width=$row.width;height=$row.height}
        }
        $records[$index][$name.ToLowerInvariant()] = "$name/$leaf"
    }
}
$template = Get-Content -LiteralPath "$PSScriptRoot/Compare.html" -Raw
$template = $template.Replace('12.8', $CurrentVersion)
$data = ConvertTo-Json -InputObject $records -Compress -EscapeHandling EscapeHtml
$template.Replace('/*RECORDS*/ []', $data) | Set-Content -LiteralPath "$destination/index.html" -Encoding utf8
Write-Output "$destination/index.html"
