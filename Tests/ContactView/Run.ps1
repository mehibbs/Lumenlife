[CmdletBinding()]
param([switch]$CheckRib,[switch]$RecordedEvents)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$source="$root/Source/Lumenlife"
$out=(New-Item -ItemType Directory -Path "$root/Saved/ContactView/$([guid]::NewGuid().ToString('N'))").FullName
Write-Output "Contact scratch $out"

function Get-Section([string]$Text,[string]$Start,[string]$Stop) {
    $first=$Text.IndexOf($Start,[StringComparison]::Ordinal)
    $last=$Text.IndexOf($Stop,[StringComparison]::Ordinal)
    if($first -lt 0 -or $last -le $first){throw "Review contact fixture at $Start"}
    $Text.Substring($first,$last-$first)
}

# Use the same primitive centres as GrowthView. Keep the actual constructor,
# hand, shoulder and unfolding paths, independent of the engine or a camera.
$shoal=Get-Content -Raw "$source/LumeShoal.cpp"
@(
    Get-Section $shoal '    float Ease(' '    // A stream of grids'
    Get-Section $shoal '    enum class EBeat' '        void Pearl('
    Get-Section $shoal '        FVector Foot(' '        void Fin('
    '        void Face(float) const {}'
    '        void Fin(int,float) const {}'
    '        void Pelagic(float) const {}'
    '        void Organs(float) const {}'
    '        void Feelers(float) const {}'
    '        void Pearl(FVector,float,FLinearColor) const {}'
    Get-Section $shoal '        template<class FDraw>' '        void Anatomy()'
    '    };'
) | Set-Content "$out/Contact.inl" -Encoding utf8
$life=Get-Content -Raw "$source/LumeLife.inl"
$start=$life.IndexOf('// A trail of particles follows',[StringComparison]::Ordinal)
if($start -lt 0){throw 'Review the exchange adapter'}
# Supply cardinal axes and the positive fractional part for the standalone vectors.
$life.Substring($start).Replace('FVector::ForwardVector','FVector(1,0,0)').Replace(
    'FVector::RightVector','FVector(0,1,0)').Replace('FMath::Frac(','Fraction(') |
    Set-Content "$out/Travel.inl" -Encoding utf8
New-Item -ItemType File -Path "$out/CoreMinimal.h" | Out-Null
$flags=@()
if($RecordedEvents){$flags+='/DRECORDED_EVENTS'}
if($CheckRib){
    $works=Get-Content -Raw "$source/LumeWorks.cpp"
    @(
        Get-Section $works 'static const FVector Up(' '// The reeds and their joints'
        Get-Section $works 'static bool LinkedOnce(' '// A folded blade.'
        '};'
    ) | Set-Content "$out/Spine.inl" -Encoding utf8
    $flags+='/DCHECK_RIB'
}
$pf=[Environment]::GetFolderPath('ProgramFilesX86')
$vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if(!$vs){throw 'Install MSVC Desktop C++ tools'}
$version=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
$vc="$vs/VC/Tools/MSVC/$version"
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
    $common='/nologo','/O2','/cgthreads1','/fp:strict','/MD','/utf-8'
    & $compiler @common /TC /std:c11 /c /FoNative.obj "$root/LumenCore/LumenCore.c"
    if($LASTEXITCODE){throw 'Native compilation failed'}
    & $compiler @common @flags /std:c++17 /EHsc /W4 /WX /I. "/I$source" "/I$root/Source/ThirdParty/Lumen" /FeContact.exe "$PSScriptRoot/Contact.cpp" Native.obj
    if($LASTEXITCODE){throw 'Contact adapter compilation failed'}
    & ./Contact.exe | Tee-Object Contact.txt
    if($LASTEXITCODE){throw 'Contact geometry regression'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
