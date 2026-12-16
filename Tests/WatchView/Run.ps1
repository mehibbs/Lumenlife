[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$out=New-Item -ItemType Directory -Path "$root/Saved/WatchView/$([guid]::NewGuid().ToString('N'))"
$pf=[Environment]::GetFolderPath('ProgramFilesX86')
$vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if(!$vs){throw 'Install MSVC Desktop C++ tools'}
$ver=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
$vc="$vs/VC/Tools/MSVC/$ver"
$kits="$pf/Windows Kits/10"
$sdk=Get-ChildItem "$kits/Include" -Directory | Where-Object {Test-Path "$($_.FullName)/ucrt/stdio.h"} |
    Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
if(!$sdk){throw 'Install a Windows SDK'}
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
Push-Location -LiteralPath $out.FullName
try {
    Write-Output "Watch view scratch $($out.FullName)"
    $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    # Compile the production stage adapter against a small frame and lens.
    # Input mapping, the UE component and projection need the offscreen proof.
    $adapter=Get-Content -LiteralPath "$root/Source/Lumenlife/WatchCamera.cpp"
    $adapter | Where-Object {$_ -notmatch '^#include '} | Set-Content -LiteralPath Adapter.inl -Encoding utf8
    "MSVC $ver, Windows SDK $sdk" | Set-Content -LiteralPath Results.txt
    foreach($test in 'View','Stage','Flight'){
        & "$vc/bin/Hostx64/x64/cl.exe" /nologo /std:c++17 /EHsc /O2 /cgthreads1 /fp:strict /MD /utf-8 /W4 /WX `
            /I. "/I$root/Source/Lumenlife" "/Fe$test.exe" "$PSScriptRoot/$test.cpp"
        if($LASTEXITCODE){throw "Watch $test compilation failed"}
        & "./$test.exe" | Tee-Object -FilePath Results.txt -Append
        if($LASTEXITCODE){throw "Watch $test regression"}
    }
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
