[CmdletBinding()]
param([string]$Reference)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$source="$root/Source/Lumenlife"
$out=(New-Item -ItemType Directory -Path "$root/Saved/CoastView/$([guid]::NewGuid().ToString('N'))").FullName
Write-Output "Coast geometry $out"
if($Reference){$Reference=(Resolve-Path -LiteralPath $Reference).Path}

function Get-CoastSection([string]$Body,[string]$Start,[string]$Stop){
    $first=$Body.IndexOf($Start,[StringComparison]::Ordinal)
    $last=$Body.IndexOf($Stop,[StringComparison]::Ordinal)
    if($first -lt 0 -or $last -le $first){throw "Check coast fixture at $Start"}
    $Body.Substring($first,$last-$first)
}

# Use the real patch, bed, water, wake and food builders. Replace only the
# engine math, random stream, material upload and scene component interfaces.
function Write-CoastGeometry([string]$Folder){
    $text=Get-Content -Raw -LiteralPath "$Folder/LumeHabitat.cpp"
    @(
        Get-CoastSection $text 'static float Unit(' 'template<class T> static T* Part'
        Get-CoastSection $text 'static float Shelf(' '#include "CoastDetail.inl"'
        if ($text.Contains('static void KelpBed(')) {
            Get-CoastSection $text 'constexpr double PelagicFloor' 'static void SeaArch('
        }
        Get-CoastSection (Get-Content -Raw "$Folder/CoastDetail.inl") 'static float ShelfPoint(' 'static void Ledge('
        Get-CoastSection $text 'struct FWave' '#include "CoastWater.inl"'
        Get-Content -Raw "$Folder/CoastWater.inl"
        Get-CoastSection $text 'static int32 Drift(' '} // namespace LumeCoast'
    ) | Set-Content "$out/Geometry.inl" -Encoding utf8
}

$primitives=Get-Content -Raw "$root/Tests/GrowthView/Primitives.h"
$math=Get-CoastSection $primitives '#pragma once' 'struct FVector4'
$math=$math.Replace('    int Num()', '    int Add(T Value){this->push_back(Value);return Num()-1;}
    void Reset(){this->clear();}
    void SetNum(int Size){this->resize(Size);}
    void SetNumUninitialized(int Size){this->resize(Size);}
    int Num()')
$math=$math.Replace('struct FMath{','struct FBaseMath{')
$math=$math.Replace('    double X,Y,Z;', '    static const FVector ForwardVector,RightVector;
    bool IsNearlyZero() const{return Size()<.0001;}
    static double DotProduct(FVector A,FVector B){return A|B;}
    FVector operator-() const{return {-X,-Y,-Z};}
    double X,Y,Z;')
$math | Set-Content "$out/CoastMath.h" -Encoding utf8
New-Item -ItemType File -Path "$out/CoreMinimal.h" | Out-Null
$clock=Get-Content -Raw "$source/LumeClock.cpp"
Get-CoastSection $clock '    void ProjectTaste(' '    bool BodySample(' | Set-Content "$out/Taste.inl"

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
    if($Reference){
        Write-CoastGeometry $Reference
        & $compiler @common @flags /DREFERENCE /FeBefore.exe "$PSScriptRoot/View.cpp" Native.obj
        if($LASTEXITCODE){throw 'Reference compilation failed'}
        & ./Before.exe | Tee-Object Before.txt
        if($LASTEXITCODE){throw 'Reference failed'}
    }
    Write-CoastGeometry $source
    & $compiler @common @flags /FeCoast.exe "$PSScriptRoot/View.cpp" Native.obj
    if($LASTEXITCODE){throw 'Coast compilation failed'}
    & ./Coast.exe | Tee-Object Coast.txt
    if($LASTEXITCODE){throw 'Coast regression'}
    if($Reference){
        $before=Get-Content Before.txt | Where-Object {$_ -like 'native *'}
        $after=Get-Content Coast.txt | Where-Object {$_ -like 'native *'}
        if(!$before -or (Compare-Object $before $after -SyncWindow 0)){throw 'Native samples changed'}
        Write-Output "PASS $($before.Count) matching native samples"
    }
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
