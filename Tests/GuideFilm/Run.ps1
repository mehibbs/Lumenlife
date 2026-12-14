[CmdletBinding()]
param([string]$GuideSource)
$ErrorActionPreference = 'Stop'
$root = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$source = "$root/Source/Lumenlife"
if (!$GuideSource) { $GuideSource = $source }
$GuideSource = (Resolve-Path -LiteralPath $GuideSource).Path
$out = New-Item -ItemType Directory -Path "$root/Saved/Film/$([guid]::NewGuid().ToString('N'))"
$pf = [Environment]::GetFolderPath('ProgramFilesX86')
$vs = & "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) { throw 'Install MSVC Desktop C++ tools' }
$version = (Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
$vc = "$vs/VC/Tools/MSVC/$version"
$kits = "$pf/Windows Kits/10"
$sdk = Get-ChildItem "$kits/Include" -Directory | Where-Object { Test-Path "$($_.FullName)/ucrt/stdio.h" } |
    Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1 -ExpandProperty Name
if (!$sdk) { throw 'Install a Windows SDK' }
$oldInclude = $env:INCLUDE
$oldLib = $env:LIB
Push-Location -LiteralPath $out.FullName
try {
    $env:INCLUDE = "$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB = "$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    foreach ($name in 'CoreMinimal','Containers/ChunkedArray','Misc/Base64','Misc/CommandLine','Misc/Parse','Misc/Crc','Misc/FileHelper','Misc/Paths','HAL/FileManager') {
        New-Item -ItemType File -Force -Path "include/$name.h" | Out-Null
    }
    Write-Output "MSVC $version, Windows SDK $sdk, $($out.FullName)"
    $compiler = "$vc/bin/Hostx64/x64/cl.exe"
    $flags = '/nologo','/O2','/cgthreads1','/fp:strict','/MD','/utf-8'
    & $compiler @flags /TC /std:c11 /c /FoCore.obj "$root/Bridge/LumenCore.c"
    if ($LASTEXITCODE) { throw 'Native core compilation failed' }
    & $compiler @flags /std:c++17 /EHsc /W4 /WX /Iinclude "/I$root/Source/ThirdParty/Lumen" `
        "/I$GuideSource" "/I$source" /FeFilm.exe "$PSScriptRoot/Film.cpp" "$GuideSource/FieldGuide.cpp" `
        "$source/GuideFilm.cpp" "$source/GuideFilmEdit.cpp" "$source/GuideFilmView.cpp" "$source/GuideFilmStory.cpp" `
        "$GuideSource/FieldGuideStorage.cpp" "$GuideSource/FieldGuideFormat.cpp" "$GuideSource/FieldGuideMedia.cpp" Core.obj Crypt32.lib
    if ($LASTEXITCODE) { throw 'Film compilation failed' }
    & ./Film.exe | Tee-Object -FilePath Results.txt
    if ($LASTEXITCODE) { throw 'Film regression' }
    & node "$PSScriptRoot/Offline.cjs" | Tee-Object -FilePath Results.txt -Append
    if ($LASTEXITCODE) { throw 'Offline story regression' }
} finally {
    $env:INCLUDE = $oldInclude
    $env:LIB = $oldLib
    Pop-Location
}
