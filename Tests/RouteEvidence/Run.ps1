# Serial native play and offline checks. Keep frames and state copies in scratch.
[CmdletBinding()]
param([ValidateSet('Smoke','First','Others','Report','Check','Build','Controls')][string]$Phase='Check',
    [switch]$Verify)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$dir=(New-Item -ItemType Directory -Force -Path "$root/Saved/Routes106F").FullName
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
Push-Location -LiteralPath $dir
try {
    if($Phase -in 'Smoke','Build','Controls'){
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
            & node "$PSScriptRoot/Selection.cjs"
            if($LASTEXITCODE){throw 'Location selection failed'}
            & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /cgthreads1 /fp:strict /MD /utf-8 /WX /FoControls.obj /FeControls.exe "$PSScriptRoot/Controls.c"
            if($LASTEXITCODE){throw 'Control compilation failed'}
            & ./Controls.exe
            if($LASTEXITCODE){throw 'Control matching failed'}
            return
        }
        & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /cgthreads1 /fp:strict /MD /utf-8 /WX /FoTracks.obj /FeTracks.exe "$PSScriptRoot/Tracks.c"
        if($LASTEXITCODE){throw 'Trace compilation failed'}
        if($Phase -eq 'Build'){return}
        & ./Tracks.exe 71014 smoke
        if($LASTEXITCODE){throw 'Smoke failed'}
        Set-Content -LiteralPath Digest.txt -Value (Get-FileHash Tracks.exe).Hash -Encoding ascii
        return
    }
    if($Phase -in 'First','Others'){
        if((Get-Content Digest.txt) -cne (Get-FileHash Tracks.exe).Hash){throw 'Reader changed since smoke'}
        $seeds=if($Phase -eq 'First'){@(71014)}else{71009,71002,71010}
        foreach($seed in $seeds){
            & ./Tracks.exe $seed play
            if($LASTEXITCODE){throw "Trace failed for $seed"}
        }
        return
    }
    $mode=if($Phase -eq 'Check'){'check'}elseif($Verify){'verify'}else{'report'}
    & node "$PSScriptRoot/Study.cjs" $mode
    if($LASTEXITCODE){throw 'Route checks failed'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
