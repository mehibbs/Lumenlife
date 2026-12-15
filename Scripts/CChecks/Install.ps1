#requires -Version 7.0
[CmdletBinding()]
param([string]$Archive)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot/Tools.ps1"
$pin = Import-PowerShellDataFile "$PSScriptRoot/LLVM.psd1"
Assert-ReleaseAge $pin ([DateTimeOffset]::UtcNow)
$base = [IO.Path]::GetFullPath("$PSScriptRoot/../../Saved/CChecks")
$target = "$base/$($pin.Version)"
if (!$Archive -and (Test-Path -LiteralPath $target)) {
    Assert-LLVMTools $target $pin
    Write-Output "Verified existing LLVM $($pin.Version)"
    return
}

$stage = (New-Item -ItemType Directory -Path "$base/$([guid]::NewGuid())" -Force).FullName
$name = $pin.Asset
if (!$Archive) {
    $Archive = "$stage/$name.tar.xz"
    $url = "https://github.com/llvm/llvm-project/releases/download/llvmorg-$($pin.Version)"
    $ProgressPreference = 'SilentlyContinue'
    Invoke-WebRequest "$url/$([uri]::EscapeDataString($name)).tar.xz" -OutFile $Archive
}
Assert-ToolHash $Archive $pin.ArchiveHash
if (Test-Path -LiteralPath $target) { throw "Destination already exists at $target" }
$unpacked = (New-Item -ItemType Directory -Path "$stage/llvm").FullName
$major = $pin.Version.Split('.')[0]
& "$env:SystemRoot/System32/tar.exe" -xf $Archive -C $unpacked --strip-components 1 `
    "$name/bin/clang-format.exe" "$name/bin/clang-tidy.exe" "$name/lib/clang/$major/include"
if ($LASTEXITCODE) { throw 'LLVM archive extraction failed' }
Assert-LLVMTools $unpacked $pin
[IO.Directory]::Move($unpacked, $target)
Write-Output "Installed verified LLVM $($pin.Version) in $target"
