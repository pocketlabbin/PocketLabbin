$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
    if($LASTEXITCODE){throw 'Paused'}
    $compiler=if($env:ZIG_EXE){$env:ZIG_EXE}else{(Get-Command zig.exe).Source}
    New-Item -ItemType Directory -Path build -Force|Out-Null
    & $compiler clang -cc1 -triple wasm32-unknown-unknown -std=c++17 -O2 -emit-obj -o build/test.o test.cpp
    if($LASTEXITCODE){throw 'Build failed'}
    & $compiler wasm-ld --no-entry --export-all -o build/test.wasm build/test.o
    if($LASTEXITCODE){throw 'Link failed'}
    node check.cjs
    if($LASTEXITCODE){throw 'Tests failed'}
}finally{Pop-Location}
