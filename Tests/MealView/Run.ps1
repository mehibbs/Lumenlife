[CmdletBinding()]
param([string]$RecordDirectory)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$recording=@()
if(!$RecordDirectory){$RecordDirectory="$root/Source/Lumenlife"}
if(Test-Path -LiteralPath (Join-Path $RecordDirectory 'MealRecord.inl')){
    $recording='/DMEAL_VIEW_RECORDING',"/I$((Resolve-Path -LiteralPath $RecordDirectory).Path)"
}elseif($PSBoundParameters.ContainsKey('RecordDirectory')){throw 'Missing MealRecord.inl'}
$out=New-Item -ItemType Directory -Path "$root/Saved/MealView/$([guid]::NewGuid().ToString('N'))"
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
    Write-Output "Meal view scratch $($out.FullName)"
    $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    New-Item -ItemType File -Path CoreMinimal.h | Out-Null
    & "$vc/bin/Hostx64/x64/cl.exe" /nologo /std:c++17 /EHsc /O2 /cgthreads1 /fp:strict /MD /utf-8 /W4 /WX @recording `
        /I. "/I$root/Source/Lumenlife" "/I$root/Source/ThirdParty/Lumen" /FeMeal.exe "$root/Source/Lumenlife/MealView.cpp" "$PSScriptRoot/View.cpp" Gdiplus.lib
    if($LASTEXITCODE){throw 'Meal view compilation failed'}
    & ./Meal.exe
    if($LASTEXITCODE){throw 'Meal view regression'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
