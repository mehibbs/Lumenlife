# Export exactly the two native source revisions. The wrappers remain outside
# both trees and no time probes are inserted in the core.
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$prior='36b2598e14a5622590cedf85b1d711e6f53f90de'
. "$PSScriptRoot/../NativeExport.ps1"
$inputs = Get-NativeSourcePaths
function New-BlueprintBinaries([string]$Bin){
    $candidate=git -C $root rev-parse HEAD
    if($LASTEXITCODE){throw 'Cannot read candidate revision'}
    & git -C $root diff --quiet HEAD -- @inputs
    if($LASTEXITCODE){throw 'Native changes differ from the candidate revision'}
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
    Push-Location -LiteralPath $Bin
    try {
        $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
        $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
        $compiler="$vc/bin/Hostx64/x64/cl.exe"
        $flags='/nologo','/TC','/std:c11','/O2','/fp:strict','/MD','/utf-8','/cgthreads1','/WX'
        $null = Export-NativeSource $root $prior r106 -LegacyInclude
        $null = Export-NativeSource $root $candidate r110 -LegacyInclude
        & $compiler @flags /Ir106 /LD /DENTRY=prior106 /FoPrior106.obj /FePrior106.dll "$PSScriptRoot/Adapter.c"
        if($LASTEXITCODE){throw 'Prior build failed'}
        & $compiler @flags /Ir110 /LD /DENTRY=candidate110 /FoCandidate110.obj /FeCandidate110.dll "$PSScriptRoot/Adapter.c"
        if($LASTEXITCODE){throw 'Candidate build failed'}
        foreach($name in 'Reader','Bench'){
            & $compiler @flags /Ir110 "/Fo${name}110.obj" "/Fe${name}110.exe" "$PSScriptRoot/$name.c" /link Prior106.lib Candidate110.lib
            if($LASTEXITCODE){throw "$name build failed"}
        }
        [ordered]@{prior=$prior;candidate=$candidate;msvc=$ver;sdk=$sdk;flags=$flags} |
            ConvertTo-Json | Set-Content -LiteralPath Build.json
    } finally {
        $env:INCLUDE=$oldInc
        $env:LIB=$oldLib
        Pop-Location
    }
}
