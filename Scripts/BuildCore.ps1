[CmdletBinding()]
param([switch]$Test,[switch]$Survey,[switch]$CheckEndpoints,[switch]$Carry)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$finder=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs=& $finder -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if(!$vs){throw "Install Desktop development with C++ in Visual Studio 2022 or newer"}
$ver=(Get-Content (Join-Path $vs 'VC\Auxiliary\Build\Microsoft.VCToolsVersion.default.txt') -Raw).Trim()
$vc=Join-Path $vs "VC\Tools\MSVC\$ver"
$bin=Join-Path $vc 'bin\Hostx64\x64'
$kits=Join-Path ${env:ProgramFiles(x86)} 'Windows Kits\10'
$sdk=Get-ChildItem "$kits\Include" -Directory|Where-Object {Test-Path "$($_.FullName)\ucrt\stdio.h"} |Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1 -ExpandProperty Name
if(!$sdk){throw 'A Windows SDK is required'}
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
Push-Location $root
try{
 $env:INCLUDE="$vc\include;$kits\Include\$sdk\ucrt;$kits\Include\$sdk\shared;$kits\Include\$sdk\um"
 $env:LIB="$vc\lib\x64;$kits\Lib\$sdk\ucrt\x64;$kits\Lib\$sdk\um\x64"
 New-Item -ItemType Directory -Force -Path 'Intermediate\Native'|Out-Null
 & "$bin\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /c /Zl /utf-8 /FoIntermediate\Native\Simulation.obj LumenCore\LumenCore.c
 if($LASTEXITCODE){throw "Native engine compilation failed"}
 & "$bin\lib.exe" /NOLOGO /OUT:Source\ThirdParty\Lumen\LumenCore.lib Intermediate\Native\Simulation.obj
 if($LASTEXITCODE){throw "Library failed"}
 Write-Output "MSVC $ver + SDK $sdk built LumenCore.lib"
 if($Carry){
  & "$bin\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /FoIntermediate\Native\Carry101.obj /FeIntermediate\Native\Carry101.exe Tests\Carry101.c /link Source\ThirdParty\Lumen\LumenCore.lib
  if($LASTEXITCODE){throw "Carry reader compilation failed"}
  & .\Intermediate\Native\Carry101.exe
  if($LASTEXITCODE){throw "Carry verification failed"}
 }
 if($CheckEndpoints){
  # Compile the reader against this checkout, never a previous timing build.
  & "$bin\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /I. /FoIntermediate\Native\Endpoints.obj /FeIntermediate\Native\Endpoints.exe Tests\Performance97\Native.c
  if($LASTEXITCODE){throw "Endpoint reader compilation failed"}
  & "$root\Tests\Performance97\Replay.ps1" -Reader "$root\Intermediate\Native\Endpoints.exe"
 }
 if($Test){
  & "$bin\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /FoIntermediate\Native\Check.obj /FeIntermediate\Native\Check.exe Tests\Check.c /link Source\ThirdParty\Lumen\LumenCore.lib
  if($LASTEXITCODE){throw "LumenCore check build failed"}
  & .\Intermediate\Native\Check.exe
  if($LASTEXITCODE){throw "LumenCore test failed"}
  & "$bin\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /FoIntermediate\Native\Coast.obj /FeIntermediate\Native\Coast.exe Tests\Coast.c /link Source\ThirdParty\Lumen\LumenCore.lib
  if($LASTEXITCODE){throw "Shore test build failed"}
  & .\Intermediate\Native\Coast.exe
  if($LASTEXITCODE){throw "Shore crossing regression"}
  & "$bin\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /FoIntermediate\Native\Origins.obj /FeIntermediate\Native\Origins.exe Tests\Origins.c
  if($LASTEXITCODE){throw "First Tide test build failed"}
  & .\Intermediate\Native\Origins.exe
  if($LASTEXITCODE){throw "First Tide regression"}
  & "$bin\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /FoIntermediate\Native\History.obj /FeIntermediate\Native\History.exe Tests\History.c
  if($LASTEXITCODE){throw "Observer test build failed"}
  & .\Intermediate\Native\History.exe
  if($LASTEXITCODE){throw "Observer regression"}
  & "$bin\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /FoIntermediate\Native\Lives.obj /FeIntermediate\Native\Lives.exe Tests\Lives.c
  if($LASTEXITCODE){throw "Life recorder test build failed"}
  & .\Intermediate\Native\Lives.exe
  if($LASTEXITCODE){throw "Life recorder regression"}
  & "$bin\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /FoIntermediate\Native\SocialMemory.obj /FeIntermediate\Native\SocialMemory.exe Tests\SocialMemory.c
  if($LASTEXITCODE){throw "Social memory test build failed"}
  & .\Intermediate\Native\SocialMemory.exe
  if($LASTEXITCODE){throw "Social memory regression"}
  & "$bin\cl.exe" /nologo /std:c++17 /O2 /fp:strict /EHsc /MD /utf-8 /FoIntermediate\Native\Population.obj /FeIntermediate\Native\Population.exe Tests\Population.cpp /link Source\ThirdParty\Lumen\LumenCore.lib
  if($LASTEXITCODE){throw "Population test build failed"}
  & .\Intermediate\Native\Population.exe
  if($LASTEXITCODE){throw "Population regression"}
  & "$bin\cl.exe" /nologo /std:c++17 /O2 /fp:strict /EHsc /MD /utf-8 /FoIntermediate\Native\Score.obj /FeIntermediate\Native\Score.exe Tests\Score.cpp
  if($LASTEXITCODE){throw "Score sequence test build failed"}
  & .\Intermediate\Native\Score.exe
  if($LASTEXITCODE){throw "Score sequence regression"}
  & "$bin\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /FoIntermediate\Native\Materials.obj /FeIntermediate\Native\Materials.exe Tests\Materials.c
  if($LASTEXITCODE){throw "Materials test build failed"}
  & .\Intermediate\Native\Materials.exe 306 120
  if($LASTEXITCODE){throw "Materials regression"}
  & "$bin\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /FoIntermediate\Native\Encounter.obj /FeIntermediate\Native\Encounter.exe Tests\Encounter.c
  if($LASTEXITCODE){throw "Encounter test build failed"}
  & .\Intermediate\Native\Encounter.exe | Set-Content -Encoding ascii Intermediate\Native\Encounter.csv
  if($LASTEXITCODE){throw "Encounter regression"}
  $actual=Get-Content Intermediate\Native\Encounter.csv
  $reference=Get-Content Notes\Data\5.0\Encounter.csv
  if(($actual -join '|') -cne ($reference -join '|')){throw "Encounter changed"}
  Write-Output "PASS verified Hal and Zora, Vika and Alea"
  & "$PSScriptRoot\Intelligence.ps1" -Test Replay
 }
 if($Survey){
  & "$bin\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /FoIntermediate\Native\Gatherings.obj /FeIntermediate\Native\Gatherings.exe Tests\Gatherings.c
  if($LASTEXITCODE){throw "Gatherings observer failed to build"}
  New-Item -ItemType Directory -Path Saved\Survey -Force | Out-Null
  & .\Intermediate\Native\Gatherings.exe 306 1 | Set-Content -Encoding ascii Saved\Survey\Opal.csv
  if($LASTEXITCODE){throw "Opal verification failed"}
  & .\Intermediate\Native\Gatherings.exe 3001 48 | Set-Content -Encoding ascii Saved\Survey\Baseline.csv
  if($LASTEXITCODE){throw "Cohort verification failed"}
  node Tests/Gatherings.cjs Saved/Survey/Baseline.csv Saved/Survey/Opal.csv
  if($LASTEXITCODE){throw "Survey summary failed"}
 }
}finally{
 $env:INCLUDE=$oldInc
 $env:LIB=$oldLib
 Pop-Location
}
