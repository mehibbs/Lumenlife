# Standalone CPU checks only. Never reuse timed binaries or player profiles.
[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot/../..").Path
$pf = [Environment]::GetFolderPath('ProgramFilesX86')
$vs = & "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) { throw 'Install MSVC Desktop C++' }
$version = (Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
$vc = "$vs/VC/Tools/MSVC/$version"
$kits = "$pf/Windows Kits/10"
$sdk = Get-ChildItem "$kits/Include" -Directory | Where-Object { Test-Path "$($_.FullName)/ucrt/stdio.h" } |
    Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1 -ExpandProperty Name
if (!$sdk) { throw 'Install a Windows SDK' }
$run = New-Item -ItemType Directory -Path "$root/Saved/FastForward/Session-$([guid]::NewGuid().ToString('N').Substring(0,10))"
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
    & $compiler @common /TC /std:c11 /c /FoCore.obj "$root/Bridge/LumenCore.c"
    if ($LASTEXITCODE) { throw 'Native core compilation failed' }
    & $compiler @common /std:c++17 /EHsc /W4 /Iinclude "/I$root/Source/ThirdParty/Lumen" "/I$root/Source/Lumenlife" /FeSession.exe "$PSScriptRoot/Session.cpp" Core.obj Crypt32.lib Gdiplus.lib
    if ($LASTEXITCODE) { throw 'Session compilation failed' }
    & ./Session.exe | Tee-Object -FilePath Session.log
    if ($LASTEXITCODE) { throw 'Session regression' }
} finally {
    $env:INCLUDE = $oldInclude
    $env:LIB = $oldLib
    Pop-Location
}
