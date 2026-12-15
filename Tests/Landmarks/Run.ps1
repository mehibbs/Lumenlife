# Serial native studies. Each program writes only to its own Saved folder.
[CmdletBinding()]
param([ValidateSet('Map','Arena','Places','All')][string]$Study='All',[switch]$ReportOnly,[switch]$Check)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
try {
    if(!$ReportOnly){
        $pf=[Environment]::GetFolderPath('ProgramFilesX86')
        $vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if(!$vs){throw 'Install MSVC Desktop C++ tools'}
        $ver=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
        $vc="$vs/VC/Tools/MSVC/$ver"
        $kits="$pf/Windows Kits/10"
        $sdk=Get-ChildItem "$kits/Include" -Directory | Where-Object {Test-Path "$($_.FullName)/ucrt/stdio.h"} |
            Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
        if(!$sdk){throw 'Install a Windows SDK'}
        $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
        $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
        Write-Host "MSVC $ver, Windows SDK $sdk"
    }
    foreach($test in 'Places','Map','Arena'){
        if($Study -ne 'All' -and $Study -ne $test){continue}
        $dir=New-Item -ItemType Directory -Force -Path "$root/Saved/Landmarks/$test"
        Push-Location -LiteralPath $dir
        try {
            if($test -eq 'Places'){
                if($ReportOnly){continue}
                & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /c /FoBridge.obj "$root/LumenCore/LumenCore.c"
                if($LASTEXITCODE){throw 'Native bridge build failed'}
                & "$vc/bin/Hostx64/x64/cl.exe" /nologo /std:c++17 /EHsc /O2 /fp:strict /MD /utf-8 /W4 /WX "/I$root/Source/ThirdParty/Lumen" /FoPlaces.obj /FePlaces.exe "$PSScriptRoot/Places.cpp" Bridge.obj
                if($LASTEXITCODE){throw 'Places build failed'}
                & ./Places.exe
                if($LASTEXITCODE){throw 'Places tests failed'}
                continue
            }
            if(!$ReportOnly){
                & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 "/I$root/LumenCore" "/Fo$test.obj" "/Fe$test.exe" "$PSScriptRoot/$test.c"
                if($LASTEXITCODE){throw "Build failed for $test"}
                & "./$test.exe"
                if($LASTEXITCODE){throw "$test failed"}
                if($test -eq 'Map'){
                    foreach($seed in 71003,71028){
                        foreach($arm in 0,1){
                            & ./Map.exe $seed $arm
                            if($LASTEXITCODE){throw "Map failed in $seed arm $arm"}
                            Write-Host "Observed $seed arm $arm"
                        }
                    }
                }
            }
            & node "$PSScriptRoot/$test.cjs" $root ([int]$Check.IsPresent)
            if($LASTEXITCODE){throw "Analysis failed for $test"}
            if($test -eq 'Map'){
                & node "$PSScriptRoot/Route.cjs" --study
                if($LASTEXITCODE){throw 'Map figure failed'}
                if($Check){
                    $picture=[IO.File]::ReadAllText("$dir/Summary/Perry.svg")
                    $reference=[IO.File]::ReadAllText("$root/Notes/Data/9.2/Landmarks/Perry.svg")
                    if($picture -cne $reference.Replace("`r`n","`n")){throw 'Map figure changed'}
                }
            }
        } finally {Pop-Location}
    }
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
}
