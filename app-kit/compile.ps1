param([ValidatePattern('^[a-z][a-z0-9-]{0,20}$')][string]$AppId)
$ErrorActionPreference = 'Stop'
$zig = $env:ZIG_EXE
if (!$zig) { $zig = (Get-Command zig.exe -ErrorAction SilentlyContinue).Source }
if (!$zig) { $zig = (Get-ChildItem "$env:LOCALAPPDATA/Microsoft/WinGet/Packages/zig.zig_*/*/zig.exe" | Select-Object -First 1).FullName }
if (!$zig) { throw 'Set ZIG_EXE to zig.exe' }
$dir="build/kit/$AppId"
& $zig clang -cc1 -triple wasm32-unknown-unknown -std=c++17 -O2 -Itests/mock "-I$dir" -DKIT_SELECTION -emit-obj -o "$dir/app.o" tests/shell.cpp
if ($LASTEXITCODE) {throw 'Compile failed'}
& $zig wasm-ld --no-entry --export-all -o "$dir/app.wasm" "$dir/app.o"
if ($LASTEXITCODE) {throw 'Link failed'}
