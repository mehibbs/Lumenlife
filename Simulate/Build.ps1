[CmdletBinding()]
param([string]$Destination = "$PSScriptRoot/../Saved/Spike140/Windows", [switch]$NativeOnly)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot/..").Path
$build = "$root/Intermediate/Simulate"
New-Item -ItemType Directory -Force -Path $build, $Destination | Out-Null
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$version = (Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
$vc = "$vs/VC/Tools/MSVC/$version"
$kits = "${env:ProgramFiles(x86)}\Windows Kits\10"
$sdk = Get-ChildItem "$kits/Include" -Directory | Where-Object {Test-Path "$($_.FullName)/ucrt/stdio.h"} | Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1 -ExpandProperty Name
$previousInclude = $env:INCLUDE
$previousLib = $env:LIB
Push-Location $build
try {
    $env:INCLUDE="$vc\include;$kits\Include\$sdk\ucrt;$kits\Include\$sdk\shared;$kits\Include\$sdk\um;$root\Source\ThirdParty\Lumen"
    $env:LIB="$vc\lib\x64;$kits\Lib\$sdk\ucrt\x64;$kits\Lib\$sdk\um\x64"
    $compiler = "$vc/bin/Hostx64/x64/cl.exe"
    & $compiler /nologo /O2 /fp:strict /MD /utf-8 /std:c11 /TC /c "$root/LumenCore/LumenCore.c"
    if ($LASTEXITCODE) { throw 'Core compilation failed' }
    & $compiler /nologo /O2 /fp:strict /MD /utf-8 /std:c++17 /EHsc /LD "$PSScriptRoot/Runner.cpp" LumenCore.obj /Fe:Sea140.dll
    if ($LASTEXITCODE) { throw 'Dashboard native library failed' }
    if (!$NativeOnly) {
        $fx = "$env:windir/Microsoft.NET/Framework64/v4.0.30319"
        & "$fx/csc.exe" /nologo /target:winexe /platform:x64 /optimize+ /codepage:65001 /out:Simulate.exe /r:System.Security.dll /r:System.Xaml.dll "/r:$fx\WPF\WindowsBase.dll" "/r:$fx\WPF\PresentationCore.dll" "/r:$fx\WPF\PresentationFramework.dll" "/resource:$PSScriptRoot\Dashboard.xaml,Dashboard.xaml" "$PSScriptRoot\Dashboard.cs" "$PSScriptRoot\Draw.cs" "$PSScriptRoot\Session.cs"
        if ($LASTEXITCODE) { throw 'Window compilation failed' }
    }
}
finally {
    Pop-Location
    $env:INCLUDE = $previousInclude
    $env:LIB = $previousLib
}
Copy-Item -LiteralPath "$build/Sea140.dll" -Destination $Destination -Force
if (!$NativeOnly) { Copy-Item -LiteralPath "$build/Simulate.exe" -Destination $Destination -Force }
