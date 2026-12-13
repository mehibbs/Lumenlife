[CmdletBinding()]
param([switch]$Details)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$out=(New-Item -ItemType Directory -Force -Path "$root/Saved/FamiliarFaces").FullName
$pf=[Environment]::GetFolderPath('ProgramFilesX86')
$vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if(!$vs){throw 'Install the MSVC C++ toolchain'}
$ver=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
$vc="$vs\VC\Tools\MSVC\$ver"
$kits="$pf\Windows Kits\10"
$sdk=Get-ChildItem "$kits\Include" -Directory | Where-Object {Test-Path "$($_.FullName)\ucrt\stdio.h"} |
    Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
if(!$sdk){throw 'Install a Windows SDK'}
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
try{
    $env:INCLUDE="$vc\include;$kits\Include\$sdk\ucrt;$kits\Include\$sdk\shared;$kits\Include\$sdk\um"
    $env:LIB="$vc\lib\x64;$kits\Lib\$sdk\ucrt\x64;$kits\Lib\$sdk\um\x64"
    & "$vc\bin\Hostx64\x64\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 "/Fo$out\Faces.obj" "/Fe$out\Faces.exe" "$PSScriptRoot\FamiliarFaces.c"
    if($LASTEXITCODE){throw 'Familiar Faces compilation failed'}
    if($Details){& "$out\Faces.exe" --details}else{& "$out\Faces.exe"}
    if($LASTEXITCODE){throw 'Familiar Faces regression'}
}finally{
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
}
