$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    $env:PYINSTALLER_CONFIG_DIR = Join-Path $PSScriptRoot 'build/pyinstaller-cache'
    $venv = (Resolve-Path build/env/Scripts/python.exe).Path
    $image = (Resolve-Path ../firmware/build/target/pocketpuh/firmware.bin).Path
    & $venv -B -m unittest discover
    if ($LASTEXITCODE) {throw 'Unit tests failed'}
    & $venv -B desk.py --self-test $image
    if ($LASTEXITCODE) {throw 'GUI simulation failed'}
    $fixture = (Resolve-Path ../firmware/protocol/fixtures.jsonl).Path
    $review = (Resolve-Path ../firmware/build/image-review.json).Path
    $bear = (Resolve-Path ../../brand/jaeger-bear.svg).Path
    & $venv -B -m PyInstaller --noconfirm --clean --log-level WARN --onefile --windowed --noupx --name Jaeger-Desk --specpath build --workpath build/work --distpath dist --add-data "$fixture;protocol" --add-data "$review;build" --add-data "$bear;." desk.py
    if ($LASTEXITCODE) {throw 'Packaging failed'}
    $exe = (Resolve-Path dist/Jaeger-Desk.exe).Path
    $process = Start-Process -FilePath $exe -ArgumentList "--self-test ""$image""" -WindowStyle Hidden -PassThru -Wait
    if ($process.ExitCode -ne 0) {throw 'Packaged smoke test failed'}
    $hash = Get-FileHash -LiteralPath $exe -Algorithm SHA256
    "$($hash.Hash)  Jaeger-Desk.exe" | Set-Content -Encoding ascii dist/Jaeger-Desk.exe.sha256
    Write-Host "Packaged smoke test passed. SHA-256 $($hash.Hash)"
} finally {
    Pop-Location
}
