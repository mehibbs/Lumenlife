#requires -Version 7
# The same ABI client is compiled in both languages. Use the checkout's
# own build script so no implementation path or private header is needed.
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot/../..").Path
& "$root/Scripts/BuildCore.ps1"
$out = (New-Item -ItemType Directory -Path "$root/Saved/Contracts/$([guid]::NewGuid())").FullName
Write-Output "Contract results in $out"
$oldInclude = $env:INCLUDE
$oldLib = $env:LIB
Push-Location -LiteralPath $out
try {
    $pf = [Environment]::GetFolderPath('ProgramFilesX86')
    $vs = & "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (!$vs) { throw 'Install the MSVC C++ tools' }
    $version = (Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
    $vc = "$vs/VC/Tools/MSVC/$version"
    $kits = "$pf/Windows Kits/10"
    $sdk = Get-ChildItem "$kits/Include" -Directory | Where-Object { Test-Path "$($_.FullName)/ucrt/stdio.h" } |
        Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1 -ExpandProperty Name
    if (!$sdk) { throw 'Install the Windows SDK' }
    $cl = "$vc/bin/Hostx64/x64/cl.exe"
    $env:INCLUDE = "$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB = "$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    $public = "$root/Source/ThirdParty/Lumen"
    foreach ($mode in 'C11', 'CPP17') {
        $language = if ($mode -eq 'C11') { '/TC','/std:c11' } else { '/TP','/std:c++17','/EHsc' }
        & $cl /nologo @language /O2 /fp:strict /MD /utf-8 /W4 /WX "/I$public" "/Fo$mode.obj" "/Fe$mode.exe" "$PSScriptRoot/Contracts.c" /link "$public/LumenCore.lib"
        if ($LASTEXITCODE) { throw "$mode public ABI compilation failed" }
        & "./$mode.exe" | Tee-Object -FilePath "$mode.log"
        if ($LASTEXITCODE) { throw "$mode public ABI check failed" }
    }
} finally {
    $env:INCLUDE = $oldInclude
    $env:LIB = $oldLib
    Pop-Location
}
