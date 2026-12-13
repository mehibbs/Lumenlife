# All trials run on serial native copies. Each worker owns a separate process.
[CmdletBinding()]
param([ValidateSet('Replay','Field','Probe','Switch','Social','Cost','History41')][string]$Test='Replay',
      [int]$First=61001,[int]$Count=32,[int]$Workers=4,[string]$Arms='active,frozen,readout,long',
      [int]$Minutes=30,[string]$Tag=$Test,[switch]$Reference)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
if($Tag -notmatch '^[a-zA-Z0-9_-]+$' -or $Count -lt 1 -or $Workers -lt 1 -or $Minutes -lt 1){throw 'Invalid run options'}
$finder=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs=& $finder -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$ver=(Get-Content (Join-Path $vs 'VC\Auxiliary\Build\Microsoft.VCToolsVersion.default.txt') -Raw).Trim()
$vc=Join-Path $vs "VC\Tools\MSVC\$ver"
$kits=Join-Path ${env:ProgramFiles(x86)} 'Windows Kits\10'
$sdk=Get-ChildItem "$kits\Include" -Directory |Where-Object {Test-Path "$($_.FullName)\ucrt\stdio.h"} |Sort-Object {[version]$_.Name} -Descending |Select-Object -First 1 -ExpandProperty Name
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
$dest=(New-Item -ItemType Directory "$root\Saved\Trials\$Tag" -Force).FullName
Push-Location $dest
try{
 $env:INCLUDE="$vc\include;$kits\Include\$sdk\ucrt;$kits\Include\$sdk\shared;$kits\Include\$sdk\um"
 $env:LIB="$vc\lib\x64;$kits\Lib\$sdk\ucrt\x64;$kits\Lib\$sdk\um\x64"
 $cc="$vc\bin\Hostx64\x64\cl.exe"
 $flags=@('/nologo','/TC','/std:c11','/O2','/fp:strict','/MD','/utf-8')
 "MSVC $ver SDK $sdk | $Tag"
 if($Test -eq 'History41'){
    $prior="$root\Saved\Continuity\prior"
    if(!(Test-Path "$prior\Bridge\LumenCore.c")){throw 'Run Continuity.ps1 first'}
    Copy-Item "$root\Tests\Gatherings.c","$root\Tests\Check.c" "$prior\Tests" -Force
    & $cc @flags "$prior\Tests\Gatherings.c" /FeGatherings.exe
    if($LASTEXITCODE){throw 'Gatherings compilation'}
    & .\Gatherings.exe 306 1 | Set-Content Opal.csv -Encoding ascii
    if($LASTEXITCODE -or (Compare-Object (Get-Content Opal.csv) (Get-Content "$root\Notes\Data\Opal.csv") -SyncWindow 0)){throw '4.1 archive mismatch'}
    & $cc @flags "$prior\Tests\Check.c" "$prior\Bridge\LumenCore.c" /FeCheck.exe
    if($LASTEXITCODE){throw 'Check compilation'}
    node "$root\Tests\Parity.cjs" "$root\Tests\engine-3.wasm" "$dest\Check.exe"
    if($LASTEXITCODE){throw 'Reference parity'}
    Get-Content Opal.csv | Select-String '6226|6229|7119|7129'
    return
 }
 $src="$root\Tests\$Test.c"
 if($Reference){
   if($Test -ne 'Cost'){throw 'Use Reference only for Cost'}
   $copy="$root\Saved\Reference\Tests\Cost.c"
   Copy-Item $src $copy -Force
   $src=$copy
 }
 & $cc @flags $src "/Fe$Test.exe"
 if($LASTEXITCODE){throw 'Trial compilation failed'}
 if($Test -in 'Replay','Cost','Probe','Social'){
   & ".\$Test.exe"
   if($LASTEXITCODE){throw "$Test failed"}
 }else{
    $jobs=[Math]::Min($Workers,$Count)
    $completed=@(1..$jobs | ForEach-Object -Parallel {
       $i=$_-1
       $start=[int][Math]::Floor($using:Count*$i/$using:jobs)
       $end=[int][Math]::Floor($using:Count*($i+1)/$using:jobs)
       $lines=@(& "$using:dest\$using:Test.exe" ($using:First+$start) ($end-$start) $using:Arms $using:Minutes)
       if($LASTEXITCODE -or $lines.Count -lt 2){throw "Worker $_ failed"}
       $lines | Set-Content "$using:dest\worker-$i.csv" -Encoding ascii
       $i
    } -ThrottleLimit $jobs)
    if($completed.Count -ne $jobs){throw 'A worker did not complete'}
    $all=@(Get-Content 'worker-0.csv' -TotalCount 1)
    for($i=0;$i -lt $jobs;$i++){
        $all+=Get-Content "worker-$i.csv" | Select-Object -Skip 1
    }
    $all | Set-Content "$Test.csv" -Encoding ascii
    $points=if($Test -eq 'Switch'){2}elseif($Minutes -gt 10){3}elseif($Minutes -gt 2){2}else{1}
    if($all.Count -ne (1+$points*$Count*$Arms.Split(',').Count) -or
        @(Import-Csv "$Test.csv" | Group-Object seed).Count -ne $Count){throw 'Missing worlds or conditions'}
    "Recorded $($all.Count-1) rows"
 }
 $dest
}finally{$env:INCLUDE=$oldInc;$env:LIB=$oldLib;Pop-Location}
