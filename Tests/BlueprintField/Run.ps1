# Default to short recording and historical marker fixtures. Replicate is
# one serial pass of the 48 historical seas on rule 100 only.
[CmdletBinding()]
param(
    [ValidateSet('Fixtures','Replicate','Check')][string]$Phase='Fixtures',
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag='Fixtures'
)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$output=Join-Path $root "Saved/BlueprintField/$Tag"
if($Phase -eq 'Replicate' -and (Test-Path -LiteralPath $output)){
    throw 'Supply a fresh -Tag for a complete replication'
}
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
$null=New-Item -ItemType Directory -Path $output -Force
Push-Location -LiteralPath $output
try {
    & node "$PSScriptRoot/Margins.cjs"
    if($LASTEXITCODE){throw 'Historical margin check failed'}
    if($Phase -ne 'Check'){
        $pf=[Environment]::GetFolderPath('ProgramFilesX86')
        $vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if(!$vs){throw 'Install the MSVC C++ tools'}
        $ver=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
        $vc="$vs/VC/Tools/MSVC/$ver"
        $kits="$pf/Windows Kits/10"
        $sdk=Get-ChildItem "$kits/Include" -Directory | Where-Object {Test-Path "$($_.FullName)/ucrt/stdio.h"} |
            Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
        if(!$sdk){throw 'Install Windows SDK'}
        $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
        $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
        Write-Output "MSVC $ver, Windows SDK $sdk"
        $binaries=if($Phase -eq 'Fixtures'){'Controls','Reader'}else{'Reader'}
        foreach($name in $binaries){
            & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /Fo"$name.obj" /Fe"$name.exe" "$PSScriptRoot/$name.c"
            if($LASTEXITCODE){throw "$name build failed"}
        }
        $digest=(Get-FileHash -LiteralPath ./Reader.exe -Algorithm SHA256).Hash
        Write-Output "Reader SHA-256 $digest"
        if($Phase -eq 'Fixtures'){
            & ./Controls.exe
            if($LASTEXITCODE){throw 'Historical controls failed'}
            & ./Reader.exe Fixtures
            if($LASTEXITCODE){throw 'Grip fixtures failed'}
        }else{
            $job=Start-Process -FilePath "$output/Reader.exe" -ArgumentList 'Replicate' -PassThru -WindowStyle Hidden -RedirectStandardOutput "$output/Run.log" -RedirectStandardError "$output/Error.log"
            if(!$job.WaitForExit(840000)){
                $job.Kill()
                $job.WaitForExit()
                throw 'Incomplete replication at the run limit'
            }
            if($job.ExitCode){throw "Replication failed. See $output/Error.log"}
        }
    }
    & node "$PSScriptRoot/Check.cjs" $Phase
    if($LASTEXITCODE){throw 'Grip history check failed'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
