[CmdletBinding()]
param([string]$ReferenceShoal)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$source="$root/Source/Lumenlife"
$out=(New-Item -ItemType Directory -Path "$root/Saved/Portrait/$([guid]::NewGuid().ToString('N'))").FullName
Write-Output "Portrait scratch $out"

function Get-Section([string]$Text,[string]$Start,[string]$Stop) {
    $first=$Text.IndexOf($Start,[StringComparison]::Ordinal)
    $last=$Text.IndexOf($Stop,[StringComparison]::Ordinal)
    if($first -lt 0 -or $last -le $first){throw "Review portrait fixture at $Start"}
    $Text.Substring($first,$last-$first)
}

# Use the growth suite's arithmetic with the extra operations used by the film.
$primitives=Get-Content -Raw "$root/Tests/GrowthView/Primitives.h"
$math=Get-Section $primitives '#pragma once' 'struct FLayer'
$math=$math.Replace('template<class T> struct TArray', 'template<int> struct TInlineAllocator {};
template<class T,class Allocator=void> struct TArray')
$math=$math.Replace('    int Num()', '    void Add(T Value){this->push_back(Value);}
    void Reserve(int Count){this->reserve(Count);}
    const T* GetData() const{return this->data();}
    int Num()')
$math=$math.Replace('struct FMath{', 'struct FMath{
    static float Fmod(float X,float Y){return std::fmod(X,Y);}')
$math | Set-Content "$out/PortraitMath.h" -Encoding utf8
New-Item -ItemType File -Path "$out/CoreMinimal.h" | Out-Null

function Write-Geometry([string]$Path) {
    $shoal=Get-Content -Raw -LiteralPath $Path
    $shoal=$shoal.Replace('float Gap=(Centre.Z-Bed)/R-H;', 'float Gap=float((Centre.Z-Bed)/R-H);')
    $life=Get-Content -Raw "$source/LumeLife.inl"
    @(
        Get-Section $shoal '    float Ease(' '    // A stream of grids'
        Get-Section $shoal '    struct FAxes' '#include "LumeLife.inl"'
        Get-Section $life 'void FShape::Anatomy()' 'using FAnchors='
    ) | Set-Content "$out/Geometry.inl" -Encoding utf8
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
    $flags='/std:c++17','/EHsc','/W4','/WX','/I.',"/I$source","/I$root/Source/ThirdParty/Lumen"
    if($ReferenceShoal){
        Write-Geometry $ReferenceShoal
        & $compiler @common @flags /DREFERENCE /FeBefore.exe "$PSScriptRoot/View.cpp" Native.obj
        if($LASTEXITCODE){throw 'Reference compilation failed'}
        & ./Before.exe | Tee-Object Before.txt
        if($LASTEXITCODE){throw 'Reference failed'}
    }
    Write-Geometry "$source/LumeShoal.cpp"
    & $compiler @common @flags /FePortrait.exe "$PSScriptRoot/View.cpp" Native.obj
    if($LASTEXITCODE){throw 'Portrait compilation failed'}
    & ./Portrait.exe | Tee-Object Portrait.txt
    if($LASTEXITCODE){throw 'Portrait regression'}
    if($ReferenceShoal){
        $before=Get-Content Before.txt | Where-Object {$_ -like 'anchor *'}
        $after=Get-Content Portrait.txt | Where-Object {$_ -like 'anchor *'}
        if(!$before -or (Compare-Object $before $after -SyncWindow 0)){throw 'Native or anchor drift'}
        Write-Output "PASS $($before.Count) matched native and anchor samples"
    }
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
