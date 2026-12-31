# Build only. Run from the short P: mapping in the README.
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    $root = (Resolve-Path ../..).Path
    $python = "$root/build/pio-venv/Scripts/python.exe"
    if ($env:PIO_PYTHON) { $python = $env:PIO_PYTHON }
    $env:PLATFORMIO_CORE_DIR = "$root/build/pio"
    $env:PLATFORMIO_SETTING_ENABLE_TELEMETRY = 'no'
    $env:PLATFORMIO_SETTING_CHECK_PLATFORMIO_INTERVAL = '0'
    $env:PLATFORMIO_SETTING_CHECK_PLATFORMS_INTERVAL = '0'
    $env:PLATFORMIO_SETTING_CHECK_LIBRARIES_INTERVAL = '0'
    & $python -m platformio run -j 4 -e pocketpuh -e test-jaeger -e test-joy -e test-rfid
    if ($LASTEXITCODE) { throw 'Build failed' }
    # An undefined (-u) entry can appear in the ELF even if no code survived.
    $nm = "$env:PLATFORMIO_CORE_DIR/packages/toolchain-xtensa-esp32s3/bin/xtensa-esp32s3-elf-nm.exe"
    $linked = & $nm --defined-only build/target/pocketpuh/firmware.elf
    if ($LASTEXITCODE) { throw 'Cannot inspect linked code' }
    foreach ($entry in 'ui_frame','ui_key','ui_sync','ui_boot','ui_device','ui_power','ui_quick','ui_system','ui_app','dock_tick','dock_receive') {
        if (!($linked -match "^[0-9a-fA-F]+ T jaeger_$entry$")) { throw "Missing code $entry" }
    }
    node.exe tests/partitions.cjs --images
    if ($LASTEXITCODE) { throw 'Image check failed' }
} finally { Pop-Location }
