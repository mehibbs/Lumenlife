# One serial, below-normal native process. Only the development worlds.
[CmdletBinding()]
param([ValidateSet('Ecology','Score','Steer')][string]$Phase='Score',
      [switch]$Smoke,[switch]$ReportOnly,[switch]$Check)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$tag=if($Smoke){"$Phase-smoke"}else{$Phase}
$dir=(New-Item -ItemType Directory -Force -Path "$root/Saved/Forecasts/$tag").FullName
if(!$ReportOnly){
    $pf=[Environment]::GetFolderPath('ProgramFilesX86')
    $vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if(!$vs){throw 'Install MSVC with the C++ tools'}
    $ver=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
    $vc="$vs\VC\Tools\MSVC\$ver"
    $kits="$pf\Windows Kits\10"
    $sdk=Get-ChildItem "$kits\Include" -Directory | Where-Object {Test-Path "$($_.FullName)\ucrt\stdio.h"} | Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
    if(!$sdk){throw 'Install a Windows SDK'}
    $oldInc=$env:INCLUDE
    $oldLib=$env:LIB
    Push-Location -LiteralPath $dir
    try{
        $env:INCLUDE="$vc\include;$kits\Include\$sdk\ucrt;$kits\Include\$sdk\shared;$kits\Include\$sdk\um"
        $env:LIB="$vc\lib\x64;$kits\Lib\$sdk\ucrt\x64;$kits\Lib\$sdk\um\x64"
        Write-Host "MSVC $ver, Windows SDK $sdk"
        & node "$PSScriptRoot/Prepare.cjs" $root $dir $Phase
        if($LASTEXITCODE){throw 'Preparation failed'}
        & "$vc\bin\Hostx64\x64\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /FoStudy.obj /FeStudy.exe src/Tests/Study.c
        if($LASTEXITCODE){throw 'Compilation failed'}
        & ./Study.exe ([int]$Smoke.IsPresent)
        if($LASTEXITCODE){throw "$Phase failed"}
    }finally{
        Pop-Location
        $env:INCLUDE=$oldInc
        $env:LIB=$oldLib
    }
}
& node "$PSScriptRoot/Report.cjs" $root $dir $Phase ([int]$Smoke.IsPresent)
if($LASTEXITCODE){throw 'Analysis failed'}
if($Check){
    & node "$PSScriptRoot/Check.cjs" $root $dir $Phase ([int]$Smoke.IsPresent)
    if($LASTEXITCODE){throw 'Archive mismatch'}
}
