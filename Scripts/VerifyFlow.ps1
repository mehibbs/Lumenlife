# Real Home entry, identical cursor on both copies, and return without writing a save.
[CmdletBinding(DefaultParameterSetName='Shipping')]
param(
    [Parameter(ParameterSetName='Shipping')][string]$Windows,
    [Parameter(Mandatory,ParameterSetName='Editor')][switch]$Editor,
    [Parameter(ParameterSetName='Editor')][string]$Engine='C:\Program Files\Epic Games\UE_5.8',
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag='Flow',
    [ValidateRange(640,8192)][int]$Width=1920,[ValidateRange(480,8192)][int]$Height=1080,[switch]$Large
)
if(!$PSBoundParameters.ContainsKey('Tag')){$PSBoundParameters.Tag=$Tag}
& "$PSScriptRoot/VerifyStudy.ps1" -Study Flow @PSBoundParameters
