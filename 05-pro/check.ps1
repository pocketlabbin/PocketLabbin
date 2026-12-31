$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    if ($LASTEXITCODE) {throw 'Paused'}
    New-Item -ItemType Directory -Force build | Out-Null
    $zig = $env:ZIG_EXE ?? (Get-Command zig.exe -ErrorAction SilentlyContinue).Source
    if (!$zig) {$zig = (Resolve-Path '../../../PocketWarrior/.venv/Lib/site-packages/ziglang/zig.exe').Path}
    & $zig clang -cc1 -triple wasm32-unknown-unknown -std=c++17 -O2 -emit-obj -o build/test.o test.cpp
    if ($LASTEXITCODE) {throw 'Build failed'}
    & $zig wasm-ld --no-entry --export-all -o build/test.wasm build/test.o
    if ($LASTEXITCODE) {throw 'Link failed'}
    node check.cjs
    if ($LASTEXITCODE) {throw 'Tests failed'}
} finally { Pop-Location }
