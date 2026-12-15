[CmdletBinding()]
param([string]$Windows="$PSScriptRoot/../../Saved/Spike140/Windows",
    [ValidateSet('view','pair','stress')][string]$Phase='view',
    [uint32]$Seed=91638,
    [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Tag=[guid]::NewGuid().ToString('N'))
$ErrorActionPreference='Stop'
$Windows=(Resolve-Path -LiteralPath $Windows).Path
$folder="$PSScriptRoot/../../Saved/DeskChecks/$Tag"
if(Test-Path -LiteralPath $folder){throw 'Use a fresh test tag'}
New-Item -ItemType Directory -Path "$folder/bin" | Out-Null
$folder=(Resolve-Path $folder).Path
$fx="$env:windir\Microsoft.NET\Framework64\v4.0.30319"
& "$fx/csc.exe" /nologo /platform:x64 /optimize+ /codepage:65001 "/out:$folder\bin\Check.exe" /r:System.Xaml.dll "/r:$fx\WPF\WindowsBase.dll" "/r:$fx\WPF\PresentationCore.dll" "/r:$fx\WPF\PresentationFramework.dll" "$PSScriptRoot\Check.cs"
if($LASTEXITCODE){ throw 'Check compiler failed' }
Copy-Item -LiteralPath "$Windows/Simulate.exe","$Windows/Sea140.dll" -Destination "$folder/bin"
$game="$Windows/Lumenlife/Binaries/Win64/Lumenlife-Win64-Shipping.exe"
& "$folder/bin/Check.exe" $folder $Phase $Seed $game
if($LASTEXITCODE){throw "Dashboard $Phase failed"}
& "$folder/bin/Check.exe" $folder cold $Seed $game
if($LASTEXITCODE){throw 'Restore failed'}
[IO.File]::WriteAllBytes("$folder/Present.sea",[byte[]](1,2,3))
& "$folder/bin/Check.exe" $folder cold $Seed $game
if($LASTEXITCODE){throw 'Recovery failed'}
"PASS $folder"
