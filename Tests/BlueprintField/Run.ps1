# Default to short recording and historical marker fixtures. Replicate is
# one serial pass on rule 100. Pilot and Growth use the three study arms.
[CmdletBinding()]
param(
    [ValidateSet('Fixtures','Replicate','Check','Pilot','Growth','ReviewGrowth')][string]$Phase='Fixtures',
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag=$Phase,
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$PilotTag='Pilot',
    [string]$CoreRoot
)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
if(!$PSBoundParameters.ContainsKey('Tag')){
    if($Phase -eq 'Check'){$Tag='Replicate'}
    if($Phase -eq 'ReviewGrowth'){$Tag='Growth'}
}
$output=Join-Path $root "Saved/BlueprintField/$Tag"
if($Phase -in 'Replicate','Growth' -and (Test-Path -LiteralPath $output)){
    throw 'Supply a fresh -Tag for a complete replication'
}
if(!$CoreRoot){$CoreRoot=$root}
$CoreRoot=(Resolve-Path -LiteralPath $CoreRoot).Path
function Read-FieldRevision {
    $tip=git -C $CoreRoot rev-parse HEAD
    if($LASTEXITCODE){throw 'Cannot identify native source'}
    if($CoreRoot -ne $root){
        $changes=git -C $CoreRoot status --porcelain
        if($LASTEXITCODE -or $changes){throw 'External source must be a clean checkout'}
    }
    return $tip
}
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
$null=New-Item -ItemType Directory -Path $output -Force
Push-Location -LiteralPath $output
try {
    & node "$PSScriptRoot/Margins.cjs"
    if($LASTEXITCODE){throw 'Historical margin check failed'}
    $study=$Phase -in 'Pilot','Growth','ReviewGrowth'
    if($Phase -notin 'Check','ReviewGrowth'){
        if($study -and !(Test-Path -LiteralPath "$CoreRoot/Source/ThirdParty/Lumen/LumeBlueprint.h")){
            throw 'Supply -CoreRoot with the native growth study source for Pilot and Growth'
        }
        $revision=Read-FieldRevision
        Write-Output "Native source $revision"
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
        $binary=if($study){'Growth'}else{'Reader'}
        if($Phase -eq 'Growth'){
            $pilot="$root/Saved/BlueprintField/$PilotTag"
            if((Get-Content "$pilot/Source.txt" -Raw).Trim() -ne $revision){throw 'Changed core since pilot'}
            Copy-Item -LiteralPath "$pilot/Growth.exe" -Destination ./Growth.exe
        }else{
            $binaries=if($Phase -eq 'Fixtures'){'Controls','Reader'}else{$binary}
            foreach($name in $binaries){
                & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /I"$CoreRoot" /Fo"$name.obj" /Fe"$name.exe" "$PSScriptRoot/$name.c"
                if($LASTEXITCODE){throw "$name build failed"}
            }
        }
        if((Read-FieldRevision) -ne $revision){throw 'Native source changed during build'}
        $digest=(Get-FileHash -LiteralPath "./$binary.exe" -Algorithm SHA256).Hash
        Write-Output "$binary SHA-256 $digest"
        if($Phase -eq 'Growth' -and (Get-Content "$pilot/Passed.txt" -Raw).Trim() -ne $digest){throw 'Unverified pilot binary'}
        Set-Content -LiteralPath ./Source.txt -Value $revision
        if($Phase -eq 'Fixtures'){
            & ./Controls.exe
            if($LASTEXITCODE){throw 'Historical controls failed'}
            & ./Reader.exe Fixtures
            if($LASTEXITCODE){throw 'Grip fixtures failed'}
        }elseif($Phase -eq 'Pilot'){
            & ./Growth.exe Pilot
            if($LASTEXITCODE){throw 'Growth pilot failed'}
        }else{
            $limit=if($study){3540000}else{840000}
            $job=Start-Process -FilePath "$output/$binary.exe" -ArgumentList $Phase -PassThru -WindowStyle Hidden -RedirectStandardOutput "$output/Run.log" -RedirectStandardError "$output/Error.log"
            if(!$job.WaitForExit($limit)){
                $job.Kill()
                $job.WaitForExit()
                throw 'Incomplete replication at the run limit'
            }
            if($job.ExitCode){throw "Replication failed. See $output/Error.log"}
        }
    }
    if($study){ & node "$PSScriptRoot/Growth.cjs" $Phase }
    else{ & node "$PSScriptRoot/Check.cjs" $Phase }
    if($LASTEXITCODE){throw 'Grip history check failed'}
    if($Phase -in 'Growth','ReviewGrowth'){
        & node "$PSScriptRoot/Review.cjs" Generated
        if($LASTEXITCODE){throw 'Growth archive mismatch'}
    }elseif($Phase -eq 'Fixtures'){
        & node "$PSScriptRoot/Review.cjs"
        if($LASTEXITCODE){throw 'Archived field check failed'}
    }
    if($Phase -eq 'Pilot'){Set-Content -LiteralPath ./Passed.txt -Value $digest}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
