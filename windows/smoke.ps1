[CmdletBinding()]
param(
  [Parameter(Mandatory=$true)][string]$Exe,
  [string]$TestDirectory = (Join-Path $PSScriptRoot '.smoke')
)
$ErrorActionPreference = 'Stop'
$path = (Resolve-Path -LiteralPath $Exe).Path
$root = [System.IO.Directory]::CreateDirectory($ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($TestDirectory)).FullName
$report = Join-Path $root 'smoke.json'
$errors = Join-Path $root 'error.txt'
foreach ($file in @($report, $errors)) {
  if (Test-Path -LiteralPath $file -PathType Leaf) { Remove-Item -LiteralPath $file }
}
$app = Start-Process -FilePath $path -WorkingDirectory $root -ArgumentList @('--smoke', ('"' + $root + '"')) -WindowStyle Hidden -PassThru
if (-not $app.WaitForExit(30000)) {
  if (-not $app.HasExited) { $app.Kill() }
  throw 'The isolated WebView2 smoke test timed out.'
}
if (Test-Path -LiteralPath $errors) { Write-Output (Get-Content -LiteralPath $errors -Raw) }
if (Test-Path -LiteralPath $report) { Write-Output (Get-Content -LiteralPath $report -Raw) }
if ($app.ExitCode -ne 0 -or -not (Test-Path -LiteralPath $report)) { throw "Desktop test failed ($($app.ExitCode))." }
