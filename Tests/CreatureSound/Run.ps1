[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$out=(New-Item -ItemType Directory -Force -Path "$root/Saved/CreatureSound").FullName
$pf=[Environment]::GetFolderPath('ProgramFilesX86')
$vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if(!$vs){throw 'Install MSVC Desktop C++ tools'}
$ver=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
$vc="$vs/VC/Tools/MSVC/$ver"
$kits="$pf/Windows Kits/10"
$sdk=Get-ChildItem "$kits/Include" -Directory | Where-Object {Test-Path "$($_.FullName)/ucrt/stdio.h"} |
    Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
if(!$sdk){throw 'Install a Windows SDK'}

# Compile the actual event selector and envelope commands against silent voices.
function Get-ContactSection([string]$File,[string]$Start,[string]$Stop){
    $source=Get-Content -Raw -LiteralPath "$root/Source/Lumenlife/$File.cpp"
    $first=$source.IndexOf($Start,[StringComparison]::Ordinal)
    $last=$source.IndexOf($Stop,[StringComparison]::Ordinal)
    if($first -lt 0 -or $last -le $first){throw "Review the contact fixture at $Start"}
    $source.Substring($first,$last-$first)
}
@(
    'namespace {'
    Get-ContactSection SeaSound '    struct FContactEnvelope' 'void ALumeStage::BuildAudio'
    Get-ContactSection SeaSound 'void ALumeStage::ClearContacts' 'void ALumeStage::ResetAudio'
    Get-ContactSection Wildlife 'const FLumeBeat* FWildlife::ReturnDrain' 'int32 FWildlife::Reversal'
    Get-ContactSection SeaSound 'void ALumeStage::HearContact' 'void ALumeStage::SaveMix'
) | Set-Content -LiteralPath "$out/Contact.inl" -Encoding utf8

$oldInc=$env:INCLUDE
$oldLib=$env:LIB
Push-Location -LiteralPath $out
try {
    $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    & "$vc/bin/Hostx64/x64/cl.exe" /nologo /std:c++17 /EHsc /W4 /WX /utf-8 /I. "/I$root/Source/ThirdParty/Lumen" "/I$root/Source/Lumenlife" /FeContact.exe "$PSScriptRoot/Contact.cpp"
    if($LASTEXITCODE){throw 'Contact fixture compilation failed'}
    & ./Contact.exe
    if($LASTEXITCODE){throw 'Contact regression'}
    node "$PSScriptRoot/Wave.cjs"
    if($LASTEXITCODE){throw 'Contact envelope regression'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
