$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    $zig = $env:ZIG_EXE
    if (!$zig) { $zig = (Get-Command zig.exe -ErrorAction SilentlyContinue).Source }
    if (!$zig) { $zig = (Get-ChildItem "$env:LOCALAPPDATA/Microsoft/WinGet/Packages/zig.zig_*/*/zig.exe" | Select-Object -First 1).FullName }
    if (!$zig) { throw 'Set ZIG_EXE to zig.exe' }
    New-Item -ItemType Directory -Force build | Out-Null
    function Build-TestModule($name, $source, $flags) {
        & $zig clang -cc1 -triple wasm32-unknown-unknown -std=c++17 -O2 -Itests/mock @flags -emit-obj -o "build/$name.o" "tests/$source.cpp"
        if ($LASTEXITCODE) { throw "Compile failed for $name" }
        & $zig wasm-ld --allow-undefined --no-entry --export-all -o "build/$name.wasm" "build/$name.o"
        if ($LASTEXITCODE) { throw "Link failed for $name" }
    }
    Build-TestModule transport transport @()
    Build-TestModule shell shell @()
    Build-TestModule safety safety @()
    Build-TestModule JAEGER adapter @()
    Build-TestModule pocketpuh diagnostics @('-DCONFIG_IDF_TARGET_ESP32S3','-DTEST_DEFAULT')
    Build-TestModule test-jaeger diagnostics @('-DCONFIG_IDF_TARGET_ESP32S3')
    Build-TestModule test-joy diagnostics @('-DCONFIG_IDF_TARGET_ESP32C3','-DTEST_JOY')
    Build-TestModule test-rfid diagnostics @('-DCONFIG_IDF_TARGET_ESP32C3','-DTEST_RFID')
    & $zig c++ -std=c++17 -O1 -Wall -Wextra -Werror -Isrc -o build/brick_link.exe tests/brick_link.cpp
    if ($LASTEXITCODE) { throw 'Compile failed for brick_link' }
    & build/brick_link.exe
    if ($LASTEXITCODE) { throw 'Test failed in brick_link' }
    foreach ($suite in 'transport','bear','icons','shell','safety','console','netlist','diagnostics','partitions') {
        node.exe "tests/$suite.cjs"
        if ($LASTEXITCODE) { throw "Test failed in $suite" }
    }
    py -3.10 -B simulation/test_update.py
    if ($LASTEXITCODE) { throw 'Update simulation failed' }
} finally { Pop-Location }
