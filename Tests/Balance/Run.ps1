# Standalone native studies. All builds and raw records go under the output directory.
[CmdletBinding()]
param([string]$Root=(Join-Path $PSScriptRoot '../..'),
      [string]$Output,
      [ValidateSet('All','Credit','Field','Follow','Analyse')][string]$Phase='All',
      [ValidateRange(1,6)][int]$Workers=2,
      [switch]$Smoke)
$ErrorActionPreference='Stop'
$Root=(Resolve-Path -LiteralPath $Root).Path
if(!$Output){$Output=Join-Path $Root ('Saved/Balance'+$(if($Smoke){'-smoke'}else{''}))}
$dir=(New-Item -ItemType Directory -Force -Path $Output).FullName
if($Phase -eq 'Analyse'){
    & node "$PSScriptRoot/Analyse.cjs" $Root $dir
    if($LASTEXITCODE){throw 'Analysis failed'}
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
    & node "$PSScriptRoot/Prepare.cjs" $Root $dir $Phase
    if($LASTEXITCODE){throw 'Cannot build experiment copies'}
    foreach($test in 'Credit','Field'){
        if($Phase -ne 'All' -and $Phase -ne $test -and !($Phase -eq 'Follow' -and $test -eq 'Field')){continue}
        & "$vc\bin\Hostx64\x64\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 "/Fo$test.obj" "/Fe$test.exe" "src/Tests/$test.c"
        if($LASTEXITCODE){throw "$test compilation failed"}
        if($test -eq 'Credit'){
            & ./Credit.exe
            if($LASTEXITCODE){throw 'Credit exercise failed'}
        }else{
            & ./Field.exe
            if($LASTEXITCODE){throw 'Mechanism checks failed'}
            $seeds=@()
            if($Phase -ne 'Follow'){$seeds+=if($Smoke){71044}else{71001..71048}}
            if($Phase -ne 'Field'){$seeds+=if($Smoke){70020}else{70001..70064 | Where-Object {$_ -notin 70025,70063}}}
            $complete=@($seeds | ForEach-Object -Parallel {
                $ErrorActionPreference='Stop'
                Push-Location -LiteralPath $using:dir
                try {
                    & ./Field.exe $_
                    if($LASTEXITCODE){throw "Failed sea $_"}
                    Write-Host "Checked sea $_"
                    $_
                } finally { Pop-Location }
            } -ThrottleLimit $Workers)
            if($complete.Count -ne @($seeds).Count){throw 'Incomplete field survey'}
        }
    }
    if($Phase -eq 'All' -and !$Smoke){
        & node "$PSScriptRoot/Analyse.cjs" $Root $dir
        if($LASTEXITCODE){throw 'Analysis failed'}
    }
} finally {
    Pop-Location
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
}
