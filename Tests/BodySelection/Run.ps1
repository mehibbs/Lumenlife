# No population survey. One short native ledger fixture and offline checks.
[CmdletBinding()]
param([switch]$Offline,[switch]$Verify)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$output=(New-Item -Path "$root/Saved/Shore101F" -ItemType Directory -Force).FullName
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
Push-Location -LiteralPath $output
try {
    if(!$Offline){
        $pf=[Environment]::GetFolderPath('ProgramFilesX86')
        $vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if(!$vs){throw 'Install MSVC Desktop C++'}
        $ver=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
        $vc="$vs/VC/Tools/MSVC/$ver"
        $kits="$pf/Windows Kits/10"
        $sdk=Get-ChildItem "$kits/Include" -Directory | Where-Object {Test-Path "$($_.FullName)/ucrt/stdio.h"} |
            Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
        if(!$sdk){throw 'Install Windows SDK'}
        $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
        $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
        & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /FoLegacy.obj /FeLegacy.exe "$PSScriptRoot/Legacy.c"
        if($LASTEXITCODE){throw 'Ledger compilation failed'}
        & ./Legacy.exe
        if($LASTEXITCODE){throw 'Ledger fixture failed'}
        & node "$PSScriptRoot/Admissions.cjs"
        if($LASTEXITCODE){throw 'Legacy observations changed'}
        & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /FoGeometry.obj /FeGeometry.exe "$PSScriptRoot/Geometry.c"
        if($LASTEXITCODE){throw 'Geometry compilation failed'}
        & ./Geometry.exe
        if($LASTEXITCODE){throw 'Geometry fixture failed'}
        & node "$PSScriptRoot/Geometry.cjs"
        if($LASTEXITCODE){throw 'Geometry comparison failed'}
    }
    foreach($test in 'Tradeoffs','Pedigree','Safety','Selection'){
        & node "$PSScriptRoot/$test.cjs"
        if($LASTEXITCODE){throw "$test fixture failed"}
    }
    & node "$root/Tests/WorkingShore/Study.cjs" Check
    if($LASTEXITCODE){throw 'Working Shore field archive changed'}
    & node "$root/Tests/ReedOutcomes/Check.cjs"
    if($LASTEXITCODE){throw 'Reed outcome archive changed'}
    if($Verify){
        if($Offline){throw 'Run the native fixtures to verify their archived tables'}
        foreach($name in 'Legacy','Family','Contrasts','Distances'){
            $archive=Get-Content -LiteralPath "$root/Notes/Data/10.1/Fixtures/$name.csv"
            $new=Get-Content -LiteralPath "$output/$name.csv"
            if(($archive -join '|') -cne ($new -join '|')){throw "Mismatch in $name.csv"}
        }
        Write-Output 'PASS four native fixture tables match the archive'
    }
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
