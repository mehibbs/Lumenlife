# Headless native shelter study. Requires PowerShell 7 and the Windows C toolchain.
[CmdletBinding()]
param([string]$Root=(Join-Path $PSScriptRoot '../..'),[string]$Output,
      [ValidateRange(1,4)][int]$Workers=2,[switch]$Smoke,[switch]$Repeat,[switch]$AnalyseOnly)
$ErrorActionPreference='Stop'
$Root=(Resolve-Path -LiteralPath $Root).Path
if($Smoke -and $Repeat){throw 'Choose one cohort'}
if(!$Output){$Output=Join-Path $Root $(if($Smoke){'Saved/Homes/Smoke'}elseif($Repeat){'Saved/Homes/Repeat'}else{'Saved/Homes/Survey'})}
$dir=(New-Item -ItemType Directory -Force -Path $Output).FullName
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
Push-Location -LiteralPath $dir
try {
    if(!$AnalyseOnly){
        $pf=[Environment]::GetFolderPath('ProgramFilesX86')
        $vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if(!$vs){throw 'Install MSVC Desktop C++ tools'}
        $ver=(Get-Content "$vs\VC\Auxiliary\Build\Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
        $vc="$vs\VC\Tools\MSVC\$ver"
        $kits="$pf\Windows Kits\10"
        $sdk=Get-ChildItem "$kits\Include" -Directory | Where-Object {Test-Path "$($_.FullName)\ucrt\stdio.h"} | Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
        if(!$sdk){throw 'Install a Windows SDK'}
        $env:INCLUDE="$vc\include;$kits\Include\$sdk\ucrt;$kits\Include\$sdk\shared;$kits\Include\$sdk\um"
        $env:LIB="$vc\lib\x64;$kits\Lib\$sdk\ucrt\x64;$kits\Lib\$sdk\um\x64"
        Write-Host "Using MSVC $ver and SDK $sdk"
        if(!$Smoke){
            & "$vc\bin\Hostx64\x64\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 "/I$Root\LumenCore" /FoWalk.obj /FeWalk.exe "$PSScriptRoot\Walk.c"
            if($LASTEXITCODE){throw 'Walk compilation failed'}
            & ./Walk.exe ([int]$Repeat.IsPresent)
            if($LASTEXITCODE){throw 'Walk validation failed'}
        }
        & "$vc\bin\Hostx64\x64\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 "/I$Root\LumenCore" /FoHomes.obj /FeHomes.exe "$PSScriptRoot\Homes.c"
        if($LASTEXITCODE){throw 'Compilation failed'}
        & ./Homes.exe 306
        if($LASTEXITCODE){throw 'Classic regression failed'}
        $seeds=if($Smoke){71014}elseif($Repeat){71025..71048}else{71001..71024}
        $complete=@($seeds | ForEach-Object -Parallel {
            $ErrorActionPreference='Stop'
            Push-Location -LiteralPath $using:dir
            try {
                & ./Homes.exe $_
                if($LASTEXITCODE){throw "Sea $_ failed ($LASTEXITCODE)"}
                Write-Host "Checked $_"
                $_
            } finally { Pop-Location }
        } -ThrottleLimit $Workers)
        if($complete.Count -ne @($seeds).Count){throw 'Incomplete sample'}
    }
    & node "$PSScriptRoot/Analyse.cjs" $Root $dir ([int]$Smoke.IsPresent) ([int]$Repeat.IsPresent)
    if($LASTEXITCODE){throw 'Analysis failed'}
} finally {
    Pop-Location
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
}
