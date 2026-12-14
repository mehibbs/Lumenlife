# One short native fixture run. Build and proof files stay in this checkout.
[CmdletBinding(DefaultParameterSetName='Smoke')]
param(
    [Parameter(ParameterSetName='Pilot')][switch]$Pilot,
    [Parameter(ParameterSetName='Pressure')][switch]$Pressure,
    [Parameter(ParameterSetName='Teaching')][switch]$Teaching
)
$ErrorActionPreference = 'Stop'
$root = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$out = New-Item -ItemType Directory -Force -Path "$root/Saved/Practice102G/$([guid]::NewGuid().ToString('N'))"
$pf = [Environment]::GetFolderPath('ProgramFilesX86')
$vs = & "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) { throw 'Install MSVC Desktop C++ tools' }
$ver = (Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
$vc = "$vs/VC/Tools/MSVC/$ver"
$kits = "$pf/Windows Kits/10"
$sdk = Get-ChildItem "$kits/Include" -Directory | Where-Object { Test-Path "$($_.FullName)/ucrt/stdio.h" } |
    Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1 -ExpandProperty Name
if (!$sdk) { throw 'Install a Windows SDK' }
$oldInc = $env:INCLUDE
$oldLib = $env:LIB
$process = [Diagnostics.Process]::GetCurrentProcess()
$mask = $process.ProcessorAffinity.ToInt64()
Push-Location -LiteralPath $out.FullName
try {
    $process.ProcessorAffinity = [IntPtr]($mask -band (-$mask))
    $env:INCLUDE = "$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB = "$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    Write-Host "MSVC $ver, SDK $sdk. Proof in $($out.FullName)"
    $source = "$PSScriptRoot/Practice.c"
    if ($Pressure) {
        & node "$PSScriptRoot/PreparePressure.cjs"
        if ($LASTEXITCODE) { throw 'Pressure scratch preparation failed' }
        $source = 'src/Tests/Practice/Pressure.c'
    }
    & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /FePractice.exe $source
    if ($LASTEXITCODE) { throw 'Practice compilation failed' }
    $options = @()
    if ($Pilot) { $options += 'pilot' }
    if ($Teaching) { $options += 'teaching' }
    & ./Practice.exe @options | Tee-Object -FilePath Checks.log
    if ($LASTEXITCODE) { throw 'Practice fixture failed' }
} finally {
    Pop-Location
    $env:INCLUDE = $oldInc
    $env:LIB = $oldLib
    $process.ProcessorAffinity = [IntPtr]$mask
}
