param([string]$Compiler = 'zig')
$ErrorActionPreference = 'Stop'
$env:ZIG_GLOBAL_CACHE_DIR = Join-Path $PSScriptRoot '.zig-cache'
& $Compiler -cc1 -triple wasm32-unknown-unknown -emit-obj -target-feature +bulk-memory -ffreestanding -fno-builtin -O3 -ffp-contract=off -Wall -Wextra -o "$PSScriptRoot/probe.o" -x c "$PSScriptRoot/probe.c"
if ($LASTEXITCODE -ne 0) {throw 'Probe compile failed'}
& $Compiler wasm-ld --no-entry --export-memory --strip-all -o "$PSScriptRoot/probe.wasm" "$PSScriptRoot/probe.o"
if ($LASTEXITCODE -ne 0) {throw 'Probe link failed'}
