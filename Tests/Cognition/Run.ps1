# Single native worker. All instrumentation and trajectories stay under Saved.
[CmdletBinding()]
param([ValidateSet('Birth','Capacity','Family','Repeat','Report','Siblings')][string]$Phase='Birth',
      [switch]$Smoke,[switch]$Check)
$ErrorActionPreference='Stop'
if($Check -and ($Smoke -or $Phase -ne 'Report')){throw 'Use -Check with a full Report'}
$root=(Resolve-Path -LiteralPath "$PSScriptRoot/../..").Path
$folder=if($Smoke){'Cognition-smoke'}else{'Cognition'}
$dir=(New-Item -ItemType Directory -Force -Path "$root/Saved/$folder").FullName
if($Phase -eq 'Report'){
    & node "$PSScriptRoot/Analyse.cjs" $root $dir ([int]$Smoke.IsPresent)
    if($LASTEXITCODE){throw 'Analysis failed'}
    if($Check){
        $baseline=Join-Path $root 'Notes/Data/9.4/Cognition'
        $expected=Get-ChildItem -LiteralPath $baseline -Filter '*.csv' -File
        if(!$expected -or (Compare-Object $expected.Name (Get-ChildItem "$dir/Summary" -Filter '*.csv' -File).Name)){
            throw 'Different list of summaries'
        }
        foreach($ref in $expected){
            $actual=Get-Content -LiteralPath "$dir/Summary/$($ref.Name)" -Raw
            if($actual.Replace("`r","") -cne (Get-Content -LiteralPath $ref.FullName -Raw).Replace("`r","")){
                throw "Changed summary $($ref.Name)"
            }
        }
        Write-Host "Matched all $($expected.Count) archived summaries"
    }
    return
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
    Write-Host "MSVC $ver, Windows SDK $sdk"
    if($Phase -eq 'Siblings'){
        $compiler="$vc\bin\Hostx64\x64\cl.exe"
        & $compiler /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /c /FoSiblingCore.obj "$root/LumenCore/LumenCore.c"
        if($LASTEXITCODE){throw 'Core compilation failed'}
        & $compiler /nologo /std:c++17 /EHsc /O2 /fp:strict /MD /utf-8 "/I$root/Source/ThirdParty/Lumen" /FoSiblings.obj /FeSiblings.exe "$PSScriptRoot/Siblings.cpp" SiblingCore.obj
        if($LASTEXITCODE){throw 'Sibling test compilation failed'}
        & ./Siblings.exe "$root/Notes/Data/9.4/Cognition/Family.csv"
        if($LASTEXITCODE){throw 'Sibling projection failed'}
        return
    }
    $programs=if($Phase -eq 'Repeat'){'Birth','Capacity'}else{$Phase}
    foreach($name in $programs){
        & node "$PSScriptRoot/Prepare.cjs" $root $dir $name
        if($LASTEXITCODE){throw 'Preparation failed'}
        & "$vc\bin\Hostx64\x64\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 "/Fo$name.obj" "/Fe$name.exe" "src-$name/Tests/$name.c"
        if($LASTEXITCODE){throw "Compilation failed for $name"}
        $options=@()
        if($Phase -eq 'Repeat'){
            $seeds=if($Smoke){71025}else{71025..71048}
            $options=@('repeat')
            $outputDir=(New-Item -ItemType Directory -Force -Path "$dir/Repeat").FullName
        }else{
            $seeds=if($name -eq 'Family'){709,70020}elseif($Smoke){71001}elseif($name -eq 'Birth'){71001..71048}else{71001..71024}
            $outputDir=$dir
        }
        Push-Location -LiteralPath $outputDir
        try {
            foreach($seed in $seeds){
                & "$dir/$name.exe" $seed @options
                if($LASTEXITCODE){throw "Failed $name sea $seed"}
                Write-Host "Checked $name $seed"
            }
        } finally { Pop-Location }
    }
} finally {
    Pop-Location
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
}
