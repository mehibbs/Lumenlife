[CmdletBinding()]
param([string]$NativeDirectory,[string]$ReferenceHabitat)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$source="$root/Source/Lumenlife"
$native="$root/Source/ThirdParty/Lumen"
if($NativeDirectory){$native=(Resolve-Path -LiteralPath $NativeDirectory).Path}
$contract=@()
if(Test-Path -LiteralPath "$native/LumeTaste.h"){$contract+='/DTASTE_NATIVE'}
elseif($NativeDirectory){throw 'Missing LumeTaste.h'}
else{Write-Output 'Using rule and profile fixture constants until the native contract is present'}
if(Select-String -LiteralPath "$source/LumeFrame.h" -Pattern 'ParentDietUnits' -Quiet){$contract+='/DTASTE_FRAME'}
else{Write-Output 'Using local frame fixtures until the new snapshot fields are present'}

function Get-FoodPass([string]$Path){
    $text=Get-Content -Raw -LiteralPath $Path
    $start=$text.IndexOf('static int32 Drift(', [StringComparison]::Ordinal)
    $stop=$text.IndexOf('    const int32 FoodVertices=', [StringComparison]::Ordinal)
    if($start -lt 0 -or $stop -le $start){throw 'Review the food geometry boundaries'}
    $text.Substring($start,$stop-$start)+"    return M.P.Num();`n}"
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
    foreach($test in 'Geometry','Detail'){
        & "$vc/bin/Hostx64/x64/cl.exe" /nologo /std:c++17 /EHsc /O2 /cgthreads1 /fp:strict /MD /utf-8 /W4 /WX @contract `
            /I. "/I$source" "/I$native" "/I$root/Source/ThirdParty/Lumen" "/Fe$test.exe" "$PSScriptRoot/$test.cpp" Gdiplus.lib
        if($LASTEXITCODE){throw "Taste $test compilation failed"}
        & "./$test.exe"
        if($LASTEXITCODE){throw "Taste $test checks failed"}
    }
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
