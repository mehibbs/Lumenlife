param([string]$Compiler = "zig")
$ErrorActionPreference = 'Stop'
$env:ZIG_GLOBAL_CACHE_DIR = Join-Path $PSScriptRoot '.zig-cache'
& $Compiler -cc1 -triple wasm32-unknown-unknown -emit-obj -target-feature +bulk-memory -ffreestanding -fno-builtin -O3 -ffp-contract=off -Wall -Wextra -o "$PSScriptRoot/engine.o" -x c "$PSScriptRoot/src/engine.c"
if ($LASTEXITCODE -ne 0) {throw "C compiler failed"}
& $Compiler wasm-ld --no-entry --export-memory --strip-all -o "$PSScriptRoot/src/engine.wasm" "$PSScriptRoot/engine.o"
if ($LASTEXITCODE -ne 0) {throw "Compiler failed"}
Get-Item -LiteralPath "$PSScriptRoot/src/engine.wasm" | Select-Object Name,Length


