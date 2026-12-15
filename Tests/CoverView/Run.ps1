[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$source="$root/Source/Lumenlife"
$out=(New-Item -ItemType Directory -Force -Path "$root/Saved/CoverView").FullName

function Get-CoverSection([string]$Text,[string]$Start,[string]$Stop){
    $first=$Text.IndexOf($Start,[StringComparison]::Ordinal)
    $last=$Text.IndexOf($Stop,[StringComparison]::Ordinal)
    if($first -lt 0 -or $last -le $first){throw "Review cover fixture at $Start"}
    $Text.Substring($first,$last-$first)
}

# Reuse the standalone vector types. Stop at mesh upload, keeping the actual
# sweep, vertex colours, normals and triangle indices from the renderer.
$primitives=Get-Content -Raw "$root/Tests/GrowthView/Primitives.h"
$math=Get-CoverSection $primitives '#pragma once' 'struct FLayer'
$math=$math.Replace('template<class T> struct TArray','template<int> struct TInlineAllocator {};
template<class T,class Allocator=void> struct TArray')
$math=$math.Replace('    int Num()', '    int Add(T Value){
        this->push_back(Value);
        return Num()-1;
    }
    void Reserve(int Count){this->reserve(Count);}
    const T* GetData() const{return this->data();}
    int Num()')
$math=$math.Replace('static T Lerp(T A,T B,float T0)', 'static T Lerp(T A,T B,T T0)')
$math=$math.Replace('    void Normalize(){*this=GetSafeNormal();}', '    bool Normalize(){
        *this=GetSafeNormal();
        return Size()>0;
    }
    FVector operator-() const{return {-X,-Y,-Z};}
    double SizeSquared() const{return *this|*this;}
    double SizeSquared2D() const{return X*X+Y*Y;}
    static double DotProduct(FVector A,FVector B){return A|B;}')
$math=$math.Replace('    static const FVector UpVector,ZeroVector;', '    static const FVector UpVector,ZeroVector,ForwardVector,RightVector;')
$math=$math.Replace('using FVector2D=FVector;', 'inline const FVector FVector::ForwardVector{1,0,0},FVector::RightVector{0,1,0};
using FVector2D=FVector;')
$math | Set-Content "$out/CoreMinimal.h" -Encoding utf8
$works=Get-Content -Raw "$source/LumeWorks.cpp"
@(
    Get-CoverSection $works 'namespace LumeWeave' '    TWeakObjectPtr<UProceduralMeshComponent>'
    Get-CoverSection $works '    TArray<FVector> P,N;' '    void Init('
    Get-CoverSection $works '    int32 V(' '    void Draw()'
    '};'
    Get-CoverSection $works '// Transport the cross section' 'struct FLumeWorks::FBuffers'
    Get-CoverSection $works 'FVector FLumeWorks::SpinePoint' 'void FLumeWorks::Init'
) | Set-Content "$out/Geometry.inl" -Encoding utf8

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
    & $compiler @common /std:c++17 /EHsc /W4 /WX /I. "/I$source" "/I$root/Source/ThirdParty/Lumen" /FeCover.exe "$PSScriptRoot/Cover.cpp" Native.obj
    if($LASTEXITCODE){throw 'Cover compilation failed'}
    & ./Cover.exe | Tee-Object Results.txt
    if($LASTEXITCODE){throw 'Cover regression'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
