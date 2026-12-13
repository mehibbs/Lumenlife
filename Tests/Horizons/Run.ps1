[CmdletBinding()]
param([string]$Root=(Join-Path $PSScriptRoot '../..'),[string]$Output,
      [ValidateSet('Train','Transfer','Report','Bearing','Exchange')][string]$Phase='Train',
      [ValidateRange(1,4)][int]$Workers=2,[switch]$Smoke)
$ErrorActionPreference='Stop'
$Root=(Resolve-Path -LiteralPath $Root).Path
if(!$Output){$Output=Join-Path $Root ('Saved/Horizons'+$(if($Smoke){'-smoke'}else{''}))}
$dir=(New-Item -ItemType Directory -Force -Path $Output).FullName
if($Phase -eq 'Report'){
    & node "$PSScriptRoot/Analyse.cjs" $Root $dir Report
    if($LASTEXITCODE){throw 'Analysis failed'}
    return
}
if($Phase -eq 'Transfer'){
    & node "$PSScriptRoot/Analyse.cjs" $Root $dir Gate
    if($LASTEXITCODE){throw 'Check forecast criterion and reference files before running transfer'}
}
$pf=[Environment]::GetFolderPath('ProgramFilesX86')
$vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if(!$vs){throw 'Install the MSVC C++ toolchain'}
$ver=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
$vc="$vs\VC\Tools\MSVC\$ver"
$kits="$pf\Windows Kits\10"
$sdk=Get-ChildItem "$kits\Include" -Directory | Where-Object {Test-Path "$($_.FullName)\ucrt\stdio.h"} | Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
if(!$sdk){throw 'Install a Windows SDK'}
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
Push-Location -LiteralPath $dir
try {
    $env:INCLUDE="$vc\include;$kits\Include\$sdk\ucrt;$kits\Include\$sdk\shared;$kits\Include\$sdk\um"
    $env:LIB="$vc\lib\x64;$kits\Lib\$sdk\ucrt\x64;$kits\Lib\$sdk\um\x64"
    if($Phase -eq 'Exchange'){
        & "$vc\bin\Hostx64\x64\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 "/I$Root" /FoExchange.obj /FeExchange.exe "$PSScriptRoot/Exchange.c"
        if($LASTEXITCODE){throw 'Exchange compilation failed'}
        & ./Exchange.exe
        if($LASTEXITCODE){throw 'Exchange replay failed'}
        return
    }
    & node "$PSScriptRoot/Prepare.cjs" $Root $dir $Phase
    if($LASTEXITCODE){throw 'Preparation failed'}
    $name=if($Phase -eq 'Bearing'){'Bearing'}else{'Horizons'}
    & "$vc\bin\Hostx64\x64\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 "/Fo$name.obj" "/Fe$name.exe" "src/Tests/$name.c"
    if($LASTEXITCODE){throw 'Compilation failed'}
    $first=if($Phase -eq 'Transfer'){71025}else{71001}
    $seeds=if($Smoke){$first}elseif($Phase -eq 'Bearing'){71001..71048}else{$first..($first+23)}
    $complete=@($seeds | ForEach-Object -Parallel {
        $ErrorActionPreference='Stop'
        Push-Location -LiteralPath $using:dir
        try {
            & "$using:dir/$using:name.exe" $_
            if($LASTEXITCODE){throw "Failed sea $_"}
            Write-Host "Checked $_"
            $_
        } finally { Pop-Location }
    } -ThrottleLimit $Workers)
    if($complete.Count -ne @($seeds).Count){throw 'Incomplete survey'}
    if(!$Smoke){
        $analysis=if($Phase -eq 'Bearing'){'Bearing.cjs'}else{'Analyse.cjs'}
        & node "$PSScriptRoot/$analysis" $Root $dir $Phase
        if($LASTEXITCODE){throw 'Analysis failed'}
    }
} finally {
    Pop-Location
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
}
