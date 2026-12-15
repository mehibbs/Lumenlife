[CmdletBinding()]
param([string]$ViewRoot)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
if(!$ViewRoot){$ViewRoot=$root}
$view=Join-Path (Resolve-Path -LiteralPath $ViewRoot).Path 'Source/Lumenlife'
function Test-TrialFile([string]$File,[string]$Reference){
    $actual=(Get-Content -Raw -LiteralPath $File).Replace("`r`n","`n")
    $expected=(Get-Content -Raw -LiteralPath $Reference).Replace("`r`n","`n")
    if($actual -cne $expected){throw "Contact record changed in $File"}
}
$out=Join-Path $root "Saved/TipTrials/$([guid]::NewGuid().ToString('N'))"
New-Item -ItemType Directory -Path "$out/Core" | Out-Null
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
    Write-Output "MSVC $ver, SDK $sdk, scratch $out"

    # Capture owners and loads after earlier moves. Fail closed if the
    # native pickup order changes. No modified source is used by the game.
    Copy-Item -LiteralPath "$root/LumenCore/LumenCore.c" -Destination .
    Copy-Item -LiteralPath "$root/LumenCore/Core/engine.c" -Destination Core
    $code=Get-Content -Raw -LiteralPath "$root/LumenCore/Core/materials.h"
    $hooks=[ordered]@{
        'static float materials_drag(Mote *a){'='static void trials_observe(Mote *);
static int trials_pickup(Mote *);
static int trials_haul(Mote *);
static float materials_drag(Mote *a){
    trials_observe(a);'
        'if(!a->holding&&a->grip>.15f){'='if(!trials_pickup(a)&&!a->holding&&a->grip>.15f){'
        'mat_haul(a);'='if(!trials_haul(a))mat_haul(a);'
    }
    foreach($anchor in $hooks.Keys){
        if([regex]::Matches($code,[regex]::Escape($anchor)).Count -ne 1){throw "Review tip trial hook $anchor"}
        $code=$code.Replace($anchor,$hooks[$anchor])
    }
    Set-Content -LiteralPath Core/materials.h -Encoding utf8 -Value $code
    & $compiler /nologo /TC /std:c11 /O2 /cgthreads1 /fp:strict /MD /utf-8 /WX /I. "/I$root/LumenCore" "/I$root/LumenCore/Core" /FeTrials.exe "$PSScriptRoot/Trials.c"
    if($LASTEXITCODE){throw 'Tip trial compilation failed'}
    & ./Trials.exe
    if($LASTEXITCODE){throw 'Contact trial regression'}
    $archive="$root/Notes/Data/11.1/Contact"
    Test-TrialFile Poses.csv "$archive/Poses.csv"
    Test-TrialFile TipTrials.inl "$root/Source/Lumenlife/TipTrials.inl"
    # Repeat the recorded starts, then open the four reserved layouts
    # separately with exactly the same binary. The reader checks overlap.
    New-Item -ItemType Directory -Path Holdback | Out-Null
    Push-Location -LiteralPath Holdback
    try {
        & "$out/Trials.exe" reserved
        if($LASTEXITCODE){throw 'Reserved layout regression'}
        Test-TrialFile Poses.csv "$out/Poses.csv"
        Test-TrialFile TipTrials.inl "$out/TipTrials.inl"
    } finally {
        Pop-Location
    }
    & node "$PSScriptRoot/Review.cjs"
    if($LASTEXITCODE){throw 'Contact comparison check failed'}
    Test-TrialFile Comparisons.csv "$archive/Comparisons.csv"
    Test-TrialFile Counts.csv "$archive/Counts.csv"
    if((Test-Path -LiteralPath "$view/TipView.h") -or $PSBoundParameters.ContainsKey('ViewRoot')){
        & $compiler /nologo /std:c++17 /EHsc /O2 /cgthreads1 /fp:strict /MD /utf-8 /W4 /WX "/I$view" "/I$root/Source/ThirdParty/Lumen" /FeClip.exe "$PSScriptRoot/Clip.cpp" "$view/TipView.cpp"
        if($LASTEXITCODE){throw 'Turn reader compilation failed'}
        & ./Clip.exe
        if($LASTEXITCODE){throw 'Turn reader regression'}
    }else{
        Write-Output 'Checked generated frames. Supply -ViewRoot for a separate TipView checkout.'
    }
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
