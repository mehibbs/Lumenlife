[CmdletBinding()]
param(
    [ValidateSet('Fixtures','Pilot','Report','Anchors','Swap','Controls','Check')][string]$Phase='Fixtures',
    [switch]$Verify
)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$dir=(New-Item -ItemType Directory -Force -Path "$root/Saved/Shore102F").FullName
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
Push-Location -LiteralPath $dir
try {
    if($Phase -eq 'Check'){
        & node "$PSScriptRoot/Check.cjs"
        if($LASTEXITCODE){throw 'Archived attempt checks failed'}
        return
    }
    if($Phase -ne 'Report'){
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
        if($Phase -eq 'Controls'){
            # Recreate the reference files when the original 10.0 outputs
            # are absent. The report checks their canonical SHA-256 values.
            & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /FoCompare.obj /FeCompare.exe "$root/Tests/ShoreCore/Compare.c"
            if($LASTEXITCODE){throw 'Reference compilation failed'}
            foreach($seed in 709,71001,71002,71003,71004){
                & ./Compare.exe $seed > "Compare-$seed.csv"
                if($LASTEXITCODE){throw "Reference failed for $seed"}
            }
            return
        }
        $name=if($Phase -in 'Anchors','Swap'){$Phase}else{'Observe'}
        & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 "/Fo$name.obj" "/Fe$name.exe" "$PSScriptRoot/$name.c"
        if($LASTEXITCODE){throw "$name compilation failed"}
        if($name -eq 'Observe'){& ./Observe.exe $Phase}else{& "./$name.exe"}
        if($LASTEXITCODE){throw "$name failed"}
    }
    if($Phase -in 'Fixtures','Report'){
        & node "$PSScriptRoot/Analyse.cjs" $Phase
        if($LASTEXITCODE){throw 'Independent attempt analysis failed'}
    }
    if($Verify){
        $files=switch($Phase){
            'Anchors' {'Anchors'}
            'Report' {'Example','States','Summary','Passes','Opportunities','Recipient'}
            default {throw 'Use -Verify with Anchors or Report'}
        }
        foreach($name in $files){
            $expected=Get-Content -LiteralPath "$root/Notes/Data/10.2/Attempts/$name.csv"
            $actual=Get-Content -LiteralPath "$dir/$name.csv"
            if(($actual -join '|') -cne ($expected -join '|')){throw "Changed $name.csv"}
            Write-Output "PASS $name.csv"
        }
    }
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
