# Windows desktop wrapper. Uses only .NET Framework 4.x and the x64 WebView2 SDK.
[CmdletBinding()]
param(
  [Parameter(Mandatory=$true)][string]$OutputDirectory,
  [Parameter(Mandatory=$true)][string]$SdkDirectory,
  [Parameter(Mandatory=$true)][string]$Html,
  [string]$Icon = (Join-Path $PSScriptRoot '..\src\lumen.ico')
)
$ErrorActionPreference = 'Stop'
$compiler = Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
$sdk = (Resolve-Path -LiteralPath $SdkDirectory).Path
$page = (Resolve-Path -LiteralPath $Html).Path
$core = Join-Path $sdk 'lib\net462\Microsoft.Web.WebView2.Core.dll'
$forms = Join-Path $sdk 'lib\net462\Microsoft.Web.WebView2.WinForms.dll'
$loader = Join-Path $sdk 'runtimes\win-x64\native\WebView2Loader.dll'
$outFolder = [System.IO.Directory]::CreateDirectory($ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputDirectory)).FullName
$exe = Join-Path $outFolder 'Lumenlife-Landfall.exe'
$options = @(
  '/nologo', '/platform:x64', '/target:winexe', '/optimize+', '/warn:4', '/utf8output',
  '/reference:System.dll', '/reference:System.Core.dll', '/reference:System.Drawing.dll',
  '/reference:System.Windows.Forms.dll', "/reference:$core", "/reference:$forms",
  "/resource:$core,Microsoft.Web.WebView2.Core.dll",
  "/resource:$forms,Microsoft.Web.WebView2.WinForms.dll",
  "/resource:$loader,WebView2Loader.dll",
  "/resource:$sdk\LICENSE.txt,WebView2-LICENSE.txt",
  "/resource:$sdk\NOTICE.txt,WebView2-NOTICE.txt",
  "/resource:$page,index.html",
  "/win32manifest:$PSScriptRoot\Lumen.manifest",
  "/out:$exe"
)
if ($Icon -and (Test-Path -LiteralPath $Icon -PathType Leaf)) {
  $options += "/win32icon:$((Resolve-Path -LiteralPath $Icon).Path)"
}
& $compiler @options "$PSScriptRoot\Lumen.cs"
if ($LASTEXITCODE -ne 0) { throw 'The Lumenlife Windows host failed to compile.' }
Get-Item -LiteralPath $exe | Select-Object FullName,Length
