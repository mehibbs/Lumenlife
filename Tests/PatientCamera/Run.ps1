[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$source="$root/Source/Lumenlife"
$out=New-Item -ItemType Directory -Path "$root/Saved/PatientCamera/$([guid]::NewGuid().ToString('N'))"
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
    Write-Output "Patient camera scratch $($out.FullName)"
    $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    '#include "Standalone.h"' | Set-Content -LiteralPath CoreMinimal.h -Encoding utf8
    $compiler="$vc/bin/Hostx64/x64/cl.exe"
    $flags='/nologo','/O2','/cgthreads1','/fp:strict','/MD','/utf-8'
    & $compiler @flags /TC /std:c11 /c /FoCore.obj "$root/LumenCore/LumenCore.c"
    if($LASTEXITCODE){throw 'Native compilation failed'}
    & $compiler @flags /std:c++17 /EHsc /W4 /WX /I. "/I$root/Tests/ShoreReplay" "/I$root/Source/ThirdParty/Lumen" "/I$source" `
        /FePatient.exe "$source/PatientCamera.cpp" "$PSScriptRoot/Director.cpp" Core.obj Crypt32.lib
    if($LASTEXITCODE){throw 'Director compilation failed'}
    & ./Patient.exe | Tee-Object -FilePath Results.txt
    if($LASTEXITCODE){throw 'Patient camera regression'}
    # Unmodified clock and director with the real stage method bodies.
    # The offscreen proof exercises Unreal input, projection and placement.
    foreach($name in 'InputCoreTypes','Containers/ChunkedArray','Misc/Base64','Misc/CommandLine','Misc/Parse','Misc/Crc','Misc/FileHelper','Misc/Paths','HAL/FileManager'){
        New-Item -ItemType File -Force -Path "$name.h" | Out-Null
    }
    Get-Content -LiteralPath "$source/PatientStage.cpp" | Where-Object {$_ -notmatch '^#include '} |
        Set-Content -LiteralPath PatientStage.inl -Encoding utf8
    # Keep the actual order of director interruption, modal checks and key 0.
    $stage=Get-Content -Raw -LiteralPath "$source/Landfall.cpp"
    $start=$stage.IndexOf('    if (Directing() && InterruptDirector(Button))',[StringComparison]::Ordinal)
    $stop=$stage.IndexOf('    if (JustNow)',[Math]::Max(0,$start),[StringComparison]::Ordinal)
    if($start -lt 0 -or $stop -le $start){throw 'Review director input boundaries'}
    $stage.Substring($start,$stop-$start) | Set-Content -LiteralPath BeforeGuide.inl -Encoding utf8
    $hostSource=Get-Content -Raw -LiteralPath "$source/GuideHost.cpp"
    $gate=[regex]::Matches($hostSource,'(?ms)^bool ALumeStage::CanOpenGuide\(\) const.*?^\}')
    if($gate.Count -ne 1){throw 'Review Guide entry boundary'}
    $gate[0].Value | Set-Content -LiteralPath GuideGate.inl -Encoding utf8
    if($hostSource -notmatch 'constexpr unsigned GuideSchema = (\d+);'){throw 'Review guide schema adapter'}
    $schema=$Matches[1]
    & $compiler @flags /std:c++17 /EHsc /W4 /WX /I. "/I$root/Tests/ShoreReplay" "/I$root/Source/ThirdParty/Lumen" "/I$source" `
        "/DTEST_GUIDE_SCHEMA=$schema" /FeStage.exe "$PSScriptRoot/Stage.cpp" PatientCamera.obj Core.obj Crypt32.lib `
        "$source/FieldGuide.cpp" "$source/FieldGuideStorage.cpp" "$source/FieldGuideFormat.cpp" "$source/FieldGuideMedia.cpp" `
        "$source/GuideFilm.cpp" "$source/GuideFilmView.cpp" "$source/GuideFilmStory.cpp"
    if($LASTEXITCODE){throw 'Director stage compilation failed'}
    & ./Stage.exe | Tee-Object -FilePath Results.txt -Append
    if($LASTEXITCODE){throw 'Director stage regression'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
