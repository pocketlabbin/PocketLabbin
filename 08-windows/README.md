# Jäger Desk for Windows

**Offline development simulation only.** No physical port discovery, hardware access, download, erase or live flashing. The executable is unsigned. A simulated pass leaves hardware acceptance pending.

## Run locally

Use the existing Python 3.10 environment in `build/env` with [build dependencies](requirements-build.txt). First generate the firmware simulator greeting, application, test builds and image review using the [firmware project](../firmware/README.md). From this directory in PowerShell run

```powershell
./build/env/Scripts/python.exe -B -m unittest discover -v
./package.ps1
```

Packaging repeats the tests, exercises the hidden Tk window, builds a one-file executable, then runs the same simulation against the packaged app and writes a SHA-256 sidecar. Open `dist/Jaeger-Desk.exe`. Use local storage only. The CI [draft](windows-ci.yml.draft) has no trigger or publishing step.

1. **Identify** starts from the [firmware fixture](../firmware/protocol/fixtures.jsonl). Alternatively choose **Open capture** and load `../firmware/build/JAEGER.jsonl`. This must contain exactly the simulator's two compact LF-terminated lines, identify then diagnostics. The simulated MAC is formatted from the serial suffix. A rejected capture restores the fixture and clears the package fields.
2. In **File check**, browse to `../firmware/build/target/pocketpuh/firmware.bin`. Use **Load manifest** to select a trusted `../firmware/build/image-review.json`, or paste the 64 hex digits from its `pocketpuh.sha256` field. Choose **Check JAEGER application**. A rejected manifest clears the hash. Never derive the trust value from an unknown file. A hash confirms consistency only. It cannot authenticate an unsigned build.
3. **Recovery** starts fresh each run. It checks interruption, damaged copy, failed startup and successful activation. The default retains simulated settings. The optional reset applies only after successful activation. The displayed source slot stays unchanged.

**Diagnostics** exports a new CSV with simulation status, serial, simulated MAC and pending QA. Select a fresh filename and keep it in protected local storage. Use **? Help** for a short guide. The console shows recent check results. Light mode is optional.

## Architecture and failure handling

- The EXE carries a copy of the [four-target build record](../firmware/tests/partitions.cjs). A selected manifest must match that copy across all four targets, including their distinct hashes, sizes and flash layouts. Only the main application hash fills the input. Each check and trial compares the application against the pinned entry again, including when the hash was entered manually. Running from Python uses the local build record directly, so the workspace must be trusted.
- `desk.py` presents the simulator and orchestrates fault injection. `bench.py` checks the saved greeting and writes pending QA records. The diagnostics line belongs to the startup simulation, separate from the [read-only query protocol](../firmware/protocol/README.md).
- `preflight.py` enforces JAEGER, ESP32-S3, the current development version, the 8 MiB DIO profile and [3 MiB slots](../firmware/pocketpuh.csv). It validates segment bounds, padding, checksum, embedded and whole-file hashes, application markers and build record. On mismatch check for stale builds or a test, brick, partition or bootloader image. Rebuild the simulator after a firmware change.
- `recovery_sim.py` stages only verified bytes into the inactive in-memory slot. A failed trial retains the original slot. An interrupted run can be restarted from the fixture. No real backup is created.
- Hardware tooling remains deferred. No esptool backend, serial monitor, boot sequence or baud fallback is enabled. Do not connect a board or use this app for bench recovery. A future live path requires verified USB identity, reviewed controls and demonstrated bench recovery under separate authorization.
