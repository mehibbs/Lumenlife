[CmdletBinding()]
param(
    [ValidateSet('Timeline','Placement','Pilot','Guests')][string]$Phase='Timeline',
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag='Renewal105J',
    [switch]$Check
)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$out=(New-Item -ItemType Directory -Force -Path "$root/Saved/$Tag").FullName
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
Push-Location -LiteralPath $out
try {
    $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    & "$vc/bin/Hostx64/x64/cl.exe" /nologo /O2 /cgthreads1 /fp:strict /MD /utf-8 /WX /TC /std:c11 "/Fo$Phase.obj" "/Fe$Phase.exe" "$PSScriptRoot/$Phase.c"
    if($LASTEXITCODE){throw "$Phase compilation failed"}
    & "$out/$Phase.exe"
    if($LASTEXITCODE){throw "$Phase verification failed"}
    $files=if($Phase -eq 'Timeline'){'Timeline','Changes','Shade'}elseif($Phase -eq 'Pilot'){'Pilot','Turns'}else{$Phase}
    if($Check){
        foreach($name in $files){
            $expected=Get-Content -LiteralPath "$root/Notes/Data/10.5/Renewal/$name.csv"
            $actual=Get-Content -LiteralPath "$out/$name.csv"
            if(($actual -join "`n") -cne ($expected -join "`n")){throw "$name records differ"}
            Write-Output "Matched $($actual.Count-1) $name records"
        }
    }
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
