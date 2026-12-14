# Reuse the existing Git export and DLL adapter without altering their
# historical revisions. Both DLLs use the same flags and initialization.
. "$PSScriptRoot/../BlueprintPerformance/Build.ps1"
$prior='39936801cc9a09ba209de8e02cd3e193605503a8'
$adapter="$PSScriptRoot/../BlueprintPerformance/Adapter.c"

function New-TasteBinaries([string]$Bin){
    $candidate=git -C $root rev-parse HEAD
    if($LASTEXITCODE){throw 'Cannot identify the candidate revision'}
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
        Export-BlueprintCore r111 $prior
        Export-BlueprintCore r112 $candidate
        & $compiler @flags /Ir111 /LD /DENTRY=prior111 /FoPrior111.obj /FePrior111.dll $adapter
        if($LASTEXITCODE){throw 'Prior native compilation failed'}
        & $compiler @flags /Ir112 /LD /DENTRY=candidate112 /FoCandidate112.obj /FeCandidate112.dll $adapter
        if($LASTEXITCODE){throw 'Candidate native compilation failed'}
        & $compiler @flags /Ir112 /FoBench112.obj /FeBench112.exe "$PSScriptRoot/Bench.c" /link Prior111.lib Candidate112.lib
        if($LASTEXITCODE){throw 'Benchmark compilation failed'}
        [ordered]@{prior=$prior;candidate=$candidate;msvc=$ver;sdk=$sdk;flags=$flags} |
            ConvertTo-Json | Set-Content -LiteralPath Build.json
    } finally {
        $env:INCLUDE=$oldInc
        $env:LIB=$oldLib
        Pop-Location
    }
}
