[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
& node "$PSScriptRoot/Margins.cjs"
if($LASTEXITCODE){throw 'Historical food controls failed'}
