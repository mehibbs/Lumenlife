[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$out=(New-Item -ItemType Directory -Force -Path "$root/Saved/GrowthView").FullName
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
    $compiler="$vc/bin/Hostx64/x64/cl.exe"
    $common='/nologo','/O2','/fp:strict','/MD','/utf-8'
    & $compiler @common /TC /std:c11 /c /FoNative.obj "$root/LumenCore/LumenCore.c"
    if($LASTEXITCODE){throw 'Native compilation failed'}

    # Exercise the actual constructor, legs and digit centres without
    # building Unreal. The test adapter stops at the mesh primitives.
    $source=Get-Content -Raw -LiteralPath "$root/Source/Lumenlife/LumeShoal.cpp"
    function Get-ShoalSection([string]$Start,[string]$Stop){
        $first=$source.IndexOf($Start,[StringComparison]::Ordinal)
        $last=$source.IndexOf($Stop,[StringComparison]::Ordinal)
        if($first -lt 0 -or $last -le $first){throw "Review the shoal fixture at $Start"}
        $source.Substring($first,$last-$first)
    }
    @(
        Get-ShoalSection '    float Ease(' '    // A stream of grids'
        Get-ShoalSection '    enum class EBeat' '        void Pearl('
        Get-ShoalSection '        FVector Foot(' '        void Fin('
        '        void Face(float) const {} void Fin(int,float) const {} void Pelagic(float) const {}'
        '        void Organs(float) const {} void Feelers(float) const {} void Pearl(FVector,float,FLinearColor) const {}'
        Get-ShoalSection '        template<class FDraw>' '        void Anatomy()'
        '    };'
    ) | Set-Content -LiteralPath Arm.inl -Encoding utf8
    New-Item -ItemType File -Force -Path CoreMinimal.h | Out-Null
    & $compiler @common /std:c++17 /EHsc /W4 /WX /I. "/I$root/Source/Lumenlife" "/I$root/Source/ThirdParty/Lumen" /FeView.exe "$PSScriptRoot/View.cpp" Native.obj
    if($LASTEXITCODE){throw 'Renderer adapter compilation failed'}
    & ./View.exe
    if($LASTEXITCODE){throw 'Growth view regression'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
