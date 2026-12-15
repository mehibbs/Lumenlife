# Run the game clock against the native core in an isolated directory.
[CmdletBinding(DefaultParameterSetName='Replay')]
param(
    [Parameter(ParameterSetName='Birth')][switch]$Birth,
    [Parameter(ParameterSetName='Lights')][switch]$Lights,
    [Parameter(ParameterSetName='Flow')][switch]$Flow,
    [Parameter(ParameterSetName='Footing')][switch]$Footing,
    [Parameter(ParameterSetName='Renewal')][switch]$Renewal,
    [Parameter(ParameterSetName='District')][switch]$District,
    [Parameter(ParameterSetName='Blueprint')][switch]$Blueprint,
    [Parameter(ParameterSetName='Tips')][switch]$Tips,
    [Parameter(ParameterSetName='Meals')][switch]$Meals
)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$pf=[Environment]::GetFolderPath('ProgramFilesX86')
$vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if(!$vs){throw 'Install MSVC Desktop C++'}
$version=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
$vc="$vs/VC/Tools/MSVC/$version"
$kits="$pf/Windows Kits/10"
$sdk=Get-ChildItem "$kits/Include" -Directory | Where-Object {Test-Path "$($_.FullName)/ucrt/stdio.h"} | Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
if(!$sdk){throw 'Install Windows SDK'}
$out=(New-Item -ItemType Directory -Force -Path "$root/Saved/Shore110D").FullName
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
Push-Location -LiteralPath $out
try {
    $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    # Only this test translation unit sees the standalone substitutes for engine includes.
    foreach($name in 'CoreMinimal','Containers/ChunkedArray','Misc/Base64','Misc/CommandLine','Misc/Parse','Misc/Crc','Misc/FileHelper','Misc/Paths','HAL/FileManager'){
        New-Item -ItemType File -Force -Path "include/$name.h" | Out-Null
    }
    if($District){
        # Compile the real clock entry point without the Unreal-stage input methods.
        $places=Get-Content -LiteralPath "$root/Source/Lumenlife/Places.cpp" -Raw
        $entry=[regex]::Match($places,'(?ms)^TSharedPtr<FPlaceView> FLumeClock::ReadPlaces\(\) const.*?^\}')
        if(!$entry.Success){throw 'Cannot locate FLumeClock::ReadPlaces'}
        Set-Content -LiteralPath 'include/ReadPlaces.inl' -Value $entry.Value -Encoding utf8
    }
    if($Birth){
        $core="$root/Tests/Birth101/Fixture.c"
        $client="$root/Tests/Birth101/Birth.cpp"
    }elseif($Lights -or $Flow -or $Footing -or $Renewal -or $District -or $Blueprint -or $Tips -or $Meals){
        $core="$root/LumenCore/LumenCore.c"
        $client="$PSScriptRoot/$($PSCmdlet.ParameterSetName).cpp"
    }else{
        $core="$PSScriptRoot/Pair.c"
        $client="$PSScriptRoot/Replay.cpp"
    }
    $cl="$vc/bin/Hostx64/x64/cl.exe"
    & $cl /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /c /FoCore.obj $core
    if($LASTEXITCODE){throw 'Native core compilation failed'}
    & $cl /nologo /std:c++17 /EHsc /O2 /fp:strict /MD /utf-8 /W4 /WX /Iinclude "/I$root/Source/ThirdParty/Lumen" /FoReplay.obj /FeReplay.exe $client Core.obj Crypt32.lib
    if($LASTEXITCODE){throw 'Replay fixture compilation failed'}
    $run=New-Item -ItemType Directory -Path ("Run-"+[guid]::NewGuid().ToString('N').Substring(0,10))
    Write-Output "MSVC $version, Windows SDK $sdk, $($run.FullName)"
    Set-Location -LiteralPath $run.FullName
    & ../Replay.exe | Tee-Object -FilePath Replay.log
    if($LASTEXITCODE){throw 'Replay verification failed'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
