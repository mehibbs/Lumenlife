# Matched wild decisions. Each process owns independent copies and writes per-seed records.
[CmdletBinding()]
param([string]$Root=(Join-Path $PSScriptRoot '../..'),[string]$Output,
      [ValidateRange(1,2)][int]$Workers=2,[switch]$Smoke,[switch]$AnalyseOnly,[switch]$RelayOnly)
$ErrorActionPreference='Stop'
$Root=(Resolve-Path -LiteralPath $Root).Path
if(!$Output){$Output=Join-Path $Root ('Saved/Culture'+$(if($Smoke){'-smoke'}else{''}))}
$dir=(New-Item -ItemType Directory -Path $Output -Force).FullName
$count=if($Smoke){1}else{24}
if(!$AnalyseOnly){
    $pf=[Environment]::GetFolderPath('ProgramFilesX86')
    $finder=Join-Path $pf 'Microsoft Visual Studio\Installer\vswhere.exe'
    $vs=& $finder -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if(!$vs){throw 'Install MSVC Desktop C++ tools'}
    $ver=(Get-Content (Join-Path $vs 'VC\Auxiliary\Build\Microsoft.VCToolsVersion.default.txt') -Raw).Trim()
    $vc=Join-Path $vs "VC\Tools\MSVC\$ver"
    $kits=Join-Path $pf 'Windows Kits\10'
    $sdk=Get-ChildItem "$kits\Include" -Directory | Where-Object {Test-Path "$($_.FullName)\ucrt\stdio.h"} | Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
    if(!$sdk){throw 'Install a Windows SDK'}
    $oldInc=$env:INCLUDE
    $oldLib=$env:LIB
    Push-Location -LiteralPath $dir
    try {
        $env:INCLUDE="$vc\include;$kits\Include\$sdk\ucrt;$kits\Include\$sdk\shared;$kits\Include\$sdk\um"
        $env:LIB="$vc\lib\x64;$kits\Lib\$sdk\ucrt\x64;$kits\Lib\$sdk\um\x64"
        Write-Host "MSVC $ver and SDK $sdk"
        & node "$PSScriptRoot/Prepare.cjs" $Root $dir
        if($LASTEXITCODE){throw 'Scratch copy failed'}
        & "$vc\bin\Hostx64\x64\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /FoCulture.obj /FeCulture.exe source/Tests/Culture.c
        if($LASTEXITCODE){throw 'Compilation failed'}
        & "$vc\bin\Hostx64\x64\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /FoRelay.obj /FeRelay.exe source/Tests/Relay.c
        if($LASTEXITCODE){throw 'Relay compilation failed'}
        $secondary=$RelayOnly.IsPresent
        $finished=@(71001..(71000+$count) | ForEach-Object -Parallel {
            $ErrorActionPreference='Stop'
            Push-Location -LiteralPath $using:dir
            try{
                if(!$using:secondary){
                    & ./Culture.exe $_
                    if($LASTEXITCODE){throw "Sea $_ failed ($LASTEXITCODE)"}
                }
                & ./Relay.exe $_
                if($LASTEXITCODE){throw "Chain replay in sea $_ failed ($LASTEXITCODE)"}
                Write-Host "Checked $_"
                $_
            } finally {Pop-Location}
        } -ThrottleLimit $Workers)
        if($finished.Count -ne $count){throw 'A sea failed'}
    } finally {
        $env:INCLUDE=$oldInc
        $env:LIB=$oldLib
        Pop-Location
    }
}
& node "$PSScriptRoot/Analyse.cjs" $Root $dir $count
if($LASTEXITCODE){throw 'Analysis failed'}
