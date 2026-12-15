[CmdletBinding()]
param([string]$GuideSource)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot/../..").Path
$source = "$root/Source/Lumenlife"
if (!$GuideSource) { $GuideSource = $source }
$guide = (Resolve-Path -LiteralPath $GuideSource).Path
$pf = [Environment]::GetFolderPath('ProgramFilesX86')
$vs = & "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) { throw 'Install MSVC Desktop C++' }
$version = (Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
$vc = "$vs/VC/Tools/MSVC/$version"
$kits = "$pf/Windows Kits/10"
$sdk = Get-ChildItem "$kits/Include" -Directory | Where-Object { Test-Path "$($_.FullName)/ucrt/stdio.h" } |
    Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1 -ExpandProperty Name
if (!$sdk) { throw 'Install a Windows SDK' }
$run = New-Item -ItemType Directory -Path "$root/Saved/GuideShelf/CPU-$([guid]::NewGuid().ToString('N').Substring(0,10))"
$oldInclude = $env:INCLUDE
$oldLib = $env:LIB
Push-Location -LiteralPath $run.FullName
try {
    $env:INCLUDE = "$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB = "$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    $compiler = "$vc/bin/Hostx64/x64/cl.exe"
    $common = '/nologo','/O2','/cgthreads1','/fp:strict','/MD','/utf-8','/WX'
    Write-Output "MSVC $version, SDK $sdk, $($run.FullName)"
    foreach ($name in 'InputCoreTypes','CoreMinimal','Containers/ChunkedArray','Misc/Base64','Misc/CommandLine','Misc/Parse','Misc/Crc','Misc/FileHelper','Misc/Paths','HAL/FileManager') {
        New-Item -ItemType File -Force -Path "include/$name.h" | Out-Null
    }
    Get-ChildItem -File -Path "$guide/FieldGuide*" | Get-FileHash |
        Select-Object @{Name='file';Expression={Split-Path -Leaf $_.Path}},Hash | Export-Csv -LiteralPath Backend.csv
    $hostCode = Get-Content -LiteralPath "$source/GuideHost.cpp" -Raw
    $start = $hostCode.IndexOf('void ALumeStage::CheckGuideQuestion()', [StringComparison]::Ordinal)
    if ($start -lt 0) { throw 'Missing GuideInput adapter' }
    $hostCode.Substring($start) | Set-Content -LiteralPath include/GuideDispatch.inl -Encoding utf8
    $wildlife = Get-Content -LiteralPath "$source/Wildlife.cpp" -Raw
    $names = [regex]::Matches($wildlife, '(?ms)^const TCHAR\* FWildlife::Kind.*?^\}')
    if ($names.Count -ne 1) { throw 'Review encounter name adapter' }
    $names[0].Value | Set-Content -LiteralPath include/EventName.inl -Encoding utf8
    & $compiler @common /TC /std:c11 /c /FoCore.obj "$root/LumenCore/LumenCore.c"
    if ($LASTEXITCODE) { throw 'Core compilation failed' }
    # The external backend may reside in another checkout. Keep its clock
    # includes in a separate translation unit, compiled with the same shims.
    & $compiler @common /std:c++17 /EHsc /W4 /Iinclude "/I$root/Source/ThirdParty/Lumen" "/I$source" `
        "/FI$root/Tests/ShoreReplay/Standalone.h" /c /FoGuideClock.obj "$guide/FieldGuideClock.cpp"
    if ($LASTEXITCODE) { throw 'Guide clock compilation failed' }
    & $compiler @common /std:c++17 /EHsc /W4 /Iinclude "/I$root/Source/ThirdParty/Lumen" "/I$source" "/I$guide" `
        /FeShelf.exe "$PSScriptRoot/Shelf.cpp" "$guide/FieldGuide.cpp" "$guide/FieldGuideStorage.cpp" `
        "$guide/FieldGuideFormat.cpp" "$guide/FieldGuideMedia.cpp" `
        "$source/GuideFilm.cpp" "$source/GuideFilmView.cpp" "$source/GuideFilmStory.cpp" `
        GuideClock.obj Core.obj Crypt32.lib Gdiplus.lib
    if ($LASTEXITCODE) { throw 'Guide shelf compilation failed' }
    & ./Shelf.exe | Tee-Object -FilePath Checks.log
    if ($LASTEXITCODE) { throw 'Shelf regression failed' }
} finally {
    $env:INCLUDE = $oldInclude
    $env:LIB = $oldLib
    Pop-Location
}
