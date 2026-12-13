# Run the native 7.0 encounter checks, then observe unmodified seeded shores.
[CmdletBinding()]
param([uint32]$First=70001,[ValidateRange(1,4096)][int]$Count=64,
      [ValidateRange(1,1440)][int]$Minutes=12,[switch]$CheckOnly)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$pf=[Environment]::GetFolderPath('ProgramFilesX86')
$finder=Join-Path $pf 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs=& $finder -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if(!$vs){throw 'Install MSVC Desktop C++ tools'}
$ver=(Get-Content (Join-Path $vs 'VC\Auxiliary\Build\Microsoft.VCToolsVersion.default.txt') -Raw).Trim()
$vc=Join-Path $vs "VC\Tools\MSVC\$ver"
$kits=Join-Path $pf 'Windows Kits\10'
$sdk=Get-ChildItem "$kits\Include" -Directory | Where-Object {Test-Path "$($_.FullName)\ucrt\stdio.h"} | Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
if(!$sdk){throw 'Install a Windows SDK'}
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
$dir=(New-Item -ItemType Directory "$root\Saved\Wild" -Force).FullName
try {
    $env:INCLUDE="$vc\include;$kits\Include\$sdk\ucrt;$kits\Include\$sdk\shared;$kits\Include\$sdk\um"
    $env:LIB="$vc\lib\x64;$kits\Lib\$sdk\ucrt\x64;$kits\Lib\$sdk\um\x64"
    & "$vc\bin\Hostx64\x64\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 "/Fo$dir\Wild.obj" "/Fe$dir\Wild.exe" "$root\Tests\Wild.c"
    if($LASTEXITCODE){throw 'Wild compilation failed'}
    & "$dir\Wild.exe"
    if($LASTEXITCODE){throw 'Wild mechanism checks failed'}
    if($CheckOnly){return}
    $data=@(& "$dir\Wild.exe" $First $Count $Minutes)
    if($LASTEXITCODE -or $data.Count -ne 1+$Count){throw 'Wild seed survey incomplete'}
    $file=Join-Path $dir "Wild-$First-$Count-$Minutes.csv"
    $data | Set-Content -LiteralPath $file -Encoding ascii
    $rows=$data | ConvertFrom-Csv
    $rows | Measure-Object -Property population,births,deaths,meals,shared,drains,pursued,finalDrains,scavenges -Average -Minimum -Maximum -Sum |
        Select-Object Property,Count,Sum,Average,Minimum,Maximum | Format-Table
    Write-Output $file
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
}
