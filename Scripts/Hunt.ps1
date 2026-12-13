# Longitudinal study for 7.1. Each process owns its own native world and arena.
[CmdletBinding()]
param([uint32]$First=71001,[ValidateRange(1,512)][int]$Count=48,
    [ValidateRange(30,1440)][ValidateScript({$_ % 30 -eq 0})][int]$Minutes=180,[ValidateRange(1,12)][int]$Workers=5,
    [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Tag='Survey',[switch]$CheckOnly,[switch]$Fork)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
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
$dir=(New-Item -ItemType Directory "$root\Saved\Hunt\$Tag" -Force).FullName
try {
    $env:INCLUDE="$vc\include;$kits\Include\$sdk\ucrt;$kits\Include\$sdk\shared;$kits\Include\$sdk\um"
    $env:LIB="$vc\lib\x64;$kits\Lib\$sdk\ucrt\x64;$kits\Lib\$sdk\um\x64"
    $program=if($Fork){'HuntFork'}else{'Hunt'}
    if($Fork -and ($Minutes -gt 180 -or $CheckOnly)){throw 'Use -Fork after the field survey, up to 180 minutes'}
    & "$vc\bin\Hostx64\x64\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 "/Fo$dir\$program.obj" "/Fe$dir\$program.exe" "$root\Tests\$program.c"
    if($LASTEXITCODE){throw 'Hunt compilation failed'}
    if(!$Fork){
        Push-Location -LiteralPath $dir
        try { & "$dir\Hunt.exe" } finally { Pop-Location }
        if($LASTEXITCODE){throw 'Hunt mechanism checks failed'}
    }
    if($CheckOnly){return}
    $last=[long]$First+$Count-1
    if($last -gt [int]::MaxValue){throw 'Seed range overflow'}
    $runs=@($First..$last | ForEach-Object -Parallel {
        $ErrorActionPreference='Stop'
        $seed=$_
        Push-Location -LiteralPath $using:dir
        try{
            & "$using:dir\$using:program.exe" $seed $using:Minutes
            if($LASTEXITCODE){throw "Seed $seed failed ($LASTEXITCODE)"}
            Write-Host "Completed $seed"
            $seed
        } finally { Pop-Location }
    } -ThrottleLimit $Workers)
    if($runs.Count -ne $Count){throw 'A world failed'}
    node "$root\Tests\Hunt.cjs" $dir $First $Count $Minutes ([int]$Fork.IsPresent)
    if($LASTEXITCODE){throw 'Analysis failed'}
    Write-Output "Completed $Count pairs in $dir"
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
}
