[CmdletBinding()]
param([switch]$Growth)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot/../..").Path
$proof = Join-Path "$root/Saved/EngineNative" ([guid]::NewGuid().ToString('N'))
& "$root/Simulate/Build.ps1" -NativeOnly -Destination $proof

$pf = [Environment]::GetFolderPath('ProgramFilesX86')
$vs = & "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$version = (Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
$vc = "$vs/VC/Tools/MSVC/$version"
$kits = "$pf/Windows Kits/10"
$sdk = Get-ChildItem "$kits/Include" -Directory | Where-Object {Test-Path "$($_.FullName)/ucrt/stdio.h"} |
    Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1 -ExpandProperty Name
$oldInclude = $env:INCLUDE
$oldLib = $env:LIB
Push-Location $proof
try {
    $env:INCLUDE = "$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um;$root/Source/ThirdParty/Lumen"
    $env:LIB = "$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    $compiler = "$vc/bin/Hostx64/x64/cl.exe"
    $flags = '/nologo','/O2','/fp:strict','/MD','/utf-8','/WX'
    Write-Output "MSVC $version, native DLL SHA256 $((Get-FileHash SeaDiscovery.dll).Hash)"
    & $compiler @flags /std:c11 /TC /c "$PSScriptRoot/Fixture.c"
    if ($LASTEXITCODE) { throw 'Core reference failed to compile' }
    & $compiler @flags /std:c++17 /EHsc /W4 "$PSScriptRoot/Check.cpp" Fixture.obj "$root/Intermediate/Simulate/SeaDiscovery.lib" /Fe:Check.exe
    if ($LASTEXITCODE) { throw 'Engine checks failed to compile' }
    & ./Check.exe
    if ($LASTEXITCODE) { throw 'Engine checks failed' }
    & ./Check.exe cold
    if ($LASTEXITCODE) { throw 'Cold restore failed' }
    if ($Growth) {
        & ./Check.exe growth
        if ($LASTEXITCODE) { throw 'Ordinary Wild growth failed' }
    }
}
finally {
    Pop-Location
    $env:INCLUDE = $oldInclude
    $env:LIB = $oldLib
}
