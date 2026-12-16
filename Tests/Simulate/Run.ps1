[CmdletBinding()]
param([string]$Windows="$PSScriptRoot/../../Saved/DeepTimeDiscovery/Windows",
    [ValidateSet('transport','engine','view','mind','pace','pair','intro','stress')][string]$Phase='engine',
    [uint32]$Seed=91638,
    [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Tag=[guid]::NewGuid().ToString('N'))
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$folder="$root\Saved\DeskChecks\$Tag"
if(Test-Path -LiteralPath $folder){throw 'Use a fresh test tag'}
New-Item -ItemType Directory -Path "$folder\bin" | Out-Null
$fx="$env:windir\Microsoft.NET\Framework64\v4.0.30319"
$source=if($Phase -eq 'transport'){'Transport'}else{'Check'}
$compile=@("$root\Simulate\Client.cs", "$PSScriptRoot\$source.cs")
if($Phase -in 'view','mind','pace'){
    $compile=@('/r:System.Xaml.dll',"/r:$fx\WPF\WindowsBase.dll","/r:$fx\WPF\PresentationCore.dll","/r:$fx\WPF\PresentationFramework.dll","$PSScriptRoot\Desktop.cs","$PSScriptRoot\Mind.cs")
}
& "$fx/csc.exe" /nologo /platform:x64 /optimize+ /codepage:65001 "/out:$folder\bin\Check.exe" @compile
if($LASTEXITCODE){throw 'Check compiler failed'}
if($Phase -ne 'transport'){
    $Windows=(Resolve-Path -LiteralPath $Windows).Path
    Copy-Item -LiteralPath "$Windows/Engine.exe","$Windows/SeaDiscovery.dll" -Destination "$folder/bin"
    if($Phase -in 'view','mind','pace'){Copy-Item -LiteralPath "$Windows/Lumenlife.exe" -Destination "$folder/bin"}
    $game="$Windows\Lumenlife\Binaries\Win64\Lumenlife-Win64-Shipping.exe"
    if($Phase -in 'pair','intro' -and !(Test-Path -LiteralPath $game)){throw 'Missing Shipping view'}
}
& "$folder\bin\Check.exe" "$folder\profile" $Phase $Seed $game
if($LASTEXITCODE){throw "Simulation $Phase failed"}
"PASS $folder"
