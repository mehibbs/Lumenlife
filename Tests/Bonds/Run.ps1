# Compile and run the observation-only and paired natural encounter tests.
[CmdletBinding()]
param([string]$Root=(Join-Path $PSScriptRoot '../..'),[string]$Output,
      [ValidateRange(1,2)][int]$Workers=2,[switch]$Smoke,[switch]$ReportOnly,[switch]$Repeat,[switch]$Swap)
$ErrorActionPreference='Stop'
$Root=(Resolve-Path -LiteralPath $Root).Path
if($Repeat -and $Swap){throw 'Use the original cohort for the swap diagnostic'}
$first=if($Repeat){71025}else{71001}
if(!$Output){$Output=Join-Path $Root ('Saved/Bonds'+$(if($Repeat){'-repeat'}elseif($Swap){'-swap'}else{''})+$(if($Smoke){'-smoke'}else{''}))}
$dir=(New-Item -ItemType Directory -Force -Path $Output).FullName
$count=if($Smoke){1}else{24}
if(!$ReportOnly){
    $pf=[Environment]::GetFolderPath('ProgramFilesX86')
    $vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if(!$vs){throw 'Install the MSVC C++ toolchain'}
    $ver=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
    $vc="$vs\VC\Tools\MSVC\$ver"
    $kits="$pf\Windows Kits\10"
    $sdk=Get-ChildItem "$kits\Include" -Directory | Where-Object {Test-Path "$($_.FullName)\ucrt\stdio.h"} | Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
    if(!$sdk){throw 'Install Windows SDK'}
    $oldInc=$env:INCLUDE
    $oldLib=$env:LIB
    Push-Location -LiteralPath $dir
    try{
        $env:INCLUDE="$vc\include;$kits\Include\$sdk\ucrt;$kits\Include\$sdk\shared;$kits\Include\$sdk\um"
        $env:LIB="$vc\lib\x64;$kits\Lib\$sdk\ucrt\x64;$kits\Lib\$sdk\um\x64"
        Write-Host "MSVC $ver, Windows SDK $sdk"
        foreach($source in 'LumenCore','LumenCore/Core','Source/ThirdParty/Lumen'){
            $dest=New-Item -ItemType Directory -Force -Path "src/$source"
            Get-ChildItem -LiteralPath "$Root/$source" -File | Where-Object {$_.Extension -in '.c','.inc','.h'} | Copy-Item -Destination $dest.FullName
        }
        foreach($file in 'Bonds.c','Watch.h'){Copy-Item -LiteralPath "$PSScriptRoot/$file" -Destination 'src'}
        $file='src/LumenCore/Core/brain.h'
        $code=Get-Content -LiteralPath $file -Raw
        foreach($key in '#ifndef LL_TEST_TIE','#ifdef LL_TEST_AFTER_RESPONSE'){
            if([regex]::Matches($code,[regex]::Escape($key)).Count -ne 1){throw "Inspect anchor $key"}
        }
        $hooks=@'
#include "../../Watch.h"
#define LL_TEST_TIE(actor,peer,tie) read_tie(actor,peer,tie)
#define LL_TEST_AFTER_RESPONSE(actor) watch_action(actor)
'@
        Set-Content -LiteralPath $file -Encoding utf8 -Value ($hooks+[char]10+$code)
        & "$vc\bin\Hostx64\x64\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /FoBonds.obj /FeBonds.exe src/Bonds.c
        if($LASTEXITCODE){throw 'Compilation failed'}
        $seeds=$first..($first+$count-1)
        $done=@($seeds | ForEach-Object -Parallel {
            $ErrorActionPreference='Stop'
            Push-Location -LiteralPath $using:dir
            try{
                if($using:Swap){& ./Bonds.exe $_ swap}else{& ./Bonds.exe $_}
                if($LASTEXITCODE){throw "Failed seed $_"}
                Write-Host "Checked $_"
                $_
            }finally{Pop-Location}
        } -ThrottleLimit $Workers)
        if($done.Count -ne $count){throw 'Incomplete survey'}
    }finally{
        Pop-Location
        $env:INCLUDE=$oldInc
        $env:LIB=$oldLib
    }
}
& node "$PSScriptRoot/Report.cjs" $Root $dir $count $first ([int]$Swap.IsPresent)
if($LASTEXITCODE){throw 'Analysis failed'}
