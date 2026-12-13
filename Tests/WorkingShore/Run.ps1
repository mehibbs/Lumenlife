# Ordinary native reader. Fixtures do not advance a sea.
[CmdletBinding()]
param(
    [ValidateSet('Fixtures','Pilot','Report','Controls')][string]$Phase='Fixtures',
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag='Pilot'
)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$dir=(New-Item -ItemType Directory -Force -Path "$root/Saved/Shore100F/$Tag").FullName
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
Push-Location -LiteralPath $dir
try {
    if($Phase -in 'Fixtures','Pilot'){
        $pf=[Environment]::GetFolderPath('ProgramFilesX86')
        $vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if(!$vs){throw 'Install MSVC Desktop C++'}
        $ver=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
        $vc="$vs/VC/Tools/MSVC/$ver"
        $kits="$pf/Windows Kits/10"
        $sdk=Get-ChildItem "$kits/Include" -Directory | Where-Object {Test-Path "$($_.FullName)/ucrt/stdio.h"} |
            Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
        if(!$sdk){throw 'Install Windows SDK'}
        $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
        $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
        Write-Host "MSVC $ver, Windows SDK $sdk"
        & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /FoReader.obj /FeReader.exe "$PSScriptRoot/Reader.c"
        if($LASTEXITCODE){throw 'Reader compilation failed'}
        & ./Reader.exe $Phase
        if($LASTEXITCODE){throw 'Reader failed'}
    }
    if($Phase -ne 'Controls'){
        & node "$PSScriptRoot/Report.cjs" $Phase
        if($LASTEXITCODE){throw 'Census check failed'}
    }
    if($Phase -in 'Fixtures','Controls'){
        & node "$PSScriptRoot/Compare.cjs" $Phase
        if($LASTEXITCODE){throw 'Comparison check failed'}
    }
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
