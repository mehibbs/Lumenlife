[CmdletBinding()]
param([string]$DependencyRoot,[string]$ReferenceHabitat)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$source="$root/Source/Lumenlife"
$dependencies=if($DependencyRoot){(Resolve-Path -LiteralPath $DependencyRoot).Path}else{$root}
$native="$dependencies/Source/ThirdParty/Lumen"
$view="$dependencies/Source/Lumenlife"
$contract=@()
$hasNative=Test-Path -LiteralPath "$native/LumeTaste.h"
$live=$hasNative -and (Test-Path -LiteralPath "$view/GrowthRules.h") -and
    (Select-String -LiteralPath "$view/LumeFrame.h" -Pattern 'ParentDietUnits' -Quiet)
if($hasNative){$contract+='/DTASTE_NATIVE'}
else{Write-Output 'Using rule and profile fixture constants until the native contract is present'}
if($live){$contract+='/DTASTE_FRAME'}
elseif($DependencyRoot){throw 'Dependency root needs the Taste core, frame and growth rules'}
else{Write-Output 'Fixture checks only. Supply -DependencyRoot to run the live meal, snapshot and hand checks.'}

function Get-FoodPass([string]$Path){
    $text=Get-Content -Raw -LiteralPath $Path
    $start=$text.IndexOf('static int32 Drift(', [StringComparison]::Ordinal)
    $stop=$text.IndexOf('    const int32 FoodVertices=', [StringComparison]::Ordinal)
    if($start -lt 0 -or $stop -le $start){throw 'Review the food geometry boundaries'}
    $text.Substring($start,$stop-$start)+"    return M.P.Num();`n}"
}
function Get-RendererPart([string]$Text,[string]$Start,[string]$Stop){
    $first=$Text.IndexOf($Start,[StringComparison]::Ordinal)
    $last=$Text.IndexOf($Stop,[StringComparison]::Ordinal)
    if($first -lt 0 -or $last -le $first){throw "Review the renderer fixture at $Start"}
    $Text.Substring($first,$last-$first)
}
$out=New-Item -ItemType Directory -Path "$root/Saved/TasteView/$([guid]::NewGuid().ToString('N'))"
Write-Output "Taste view scratch $($out.FullName)"
Get-FoodPass "$source/LumeHabitat.cpp" | Set-Content -LiteralPath "$out/Drift.inl" -Encoding utf8
if($ReferenceHabitat){
    (Get-FoodPass $ReferenceHabitat).Replace('static int32 Drift(','static int32 ArchivedDrift(') |
        Set-Content -LiteralPath "$out/Archive.inl" -Encoding utf8
    $contract+='/DTASTE_ARCHIVE'
}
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
Push-Location -LiteralPath $out.FullName
try {
    $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    New-Item -ItemType File -Path CoreMinimal.h | Out-Null
    $cc="$vc/bin/Hostx64/x64/cl.exe"
    $flags='/nologo','/O2','/cgthreads1','/fp:strict','/MD','/utf-8'
    $tests='Geometry','Detail'
    $objects=@()
    if($live){
        $clock=Get-Content -Raw -LiteralPath "$view/LumeClock.cpp"
        Get-RendererPart $clock '    void ProjectTaste(' '    bool BodySample(' |
            Set-Content -LiteralPath ProjectTaste.inl -Encoding utf8
        # Reuse the growth suite's projection and contact assertions. The
        # constructor and legs come from the current production renderer.
        $shoal=Get-Content -Raw -LiteralPath "$source/LumeShoal.cpp"
        $growth=Get-Content -Raw -LiteralPath "$root/Tests/GrowthView/View.cpp"
        @(
            Get-RendererPart $shoal '    float Ease(' '    // A stream of grids'
            Get-RendererPart $shoal '    enum class EBeat' '        void Pearl('
            Get-RendererPart $shoal '        FVector Foot(' '        void Fin('
            '        void Face(float) const {} void Fin(int,float) const {} void Pelagic(float) const {}'
            '        void Organs(float) const {} void Feelers(float) const {} void Pearl(FVector,float,FLinearColor) const {}'
            Get-RendererPart $shoal '        template<class FDraw>' '        void Anatomy()'
            '    };'
            Get-RendererPart $growth 'using World=' 'static void Malformed('
        ) | Set-Content -LiteralPath Arm.inl -Encoding utf8
        & $cc @flags /TC /std:c11 /c /FoNative.obj "$dependencies/LumenCore/LumenCore.c"
        if($LASTEXITCODE){throw 'Taste native compilation failed'}
        $objects+='Native.obj'
        $tests+='Hands'
    }
    foreach($test in $tests){
        & $cc @flags /std:c++17 /EHsc /W4 /WX @contract /I. "/I$view" "/I$source" "/I$native" `
            "/Fe$test.exe" "$PSScriptRoot/$test.cpp" @objects Gdiplus.lib
        if($LASTEXITCODE){throw "Taste $test compilation failed"}
        & "./$test.exe"
        if($LASTEXITCODE){throw "Taste $test checks failed"}
    }
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
