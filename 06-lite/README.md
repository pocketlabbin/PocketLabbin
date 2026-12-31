> **SUPERSEDED (24 Dec 2026).** Kept as v0.6.0 history. Where it conflicts with `PocketPuh_Plan/CURRENT_PLAN_AND_RELEASE_GATES.md` (v0.7.0), v0.7.0 wins.

# PocketPuh Lite · Stage 06 / C0

This is a host simulation for the ₹2,799 Lite. [UI logic](lite.hpp) has no network, bus, display, audio, storage or USB driver. [WebAssembly test adapter](test.cpp) uses the [shared serial fixtures](../protocol/fixtures.jsonl). Run `pwsh -File check.ps1` with Zig on PATH or ZIG_EXE pointing to zig.exe. The check uses the workspace watchdog and writes only to build/. The [Node harness](check.cjs) loads the compiled WebAssembly and matches its simulated identity against the Lite fixture. Only that exact single-line JSON request is supported.

## Using the prototype

Boot normally for IR, Wi-Fi/BLE, USB HID, Mesh Comms, AI Agent, Bricks and Settings. Up and Down wrap through visible items. The host harness changes the Help flag for OK and Back, and sets inverted or Eco flags to preview their status. These menu entries launch no actions. Hold Back at power-on to select the diagnostic screen instead. Unknown observations stay unknown. Never use SIM-LITE-001 on real hardware.

The UI accepts one validated descriptor at a time. Only version 1 with power good can expose advertised features. GPS exposes GNSS, a modem exposes Cellular, a long-range module exposes LoRa, a joystick exposes its controls, and sensor or LF reader modules expose their matching menus. The Pro Extension may expose sensors, NFC, Sub-GHz and Files. Radio controls require radio enabled. Only a mounted Extension SD exposes file access. All flags are internal to the simulation. No production IDs are assigned. Discovery requires an approved adapter to [D0](../../phase-b/04-dock/README.md).

Each descriptor change revokes the current read ticket. Reject empty chunks and chunks above 128 bytes. On disconnect the transport must cancel pending reads, discard uncommitted buffers, isolate signals and stop power. Physical detach and hot-plug remain unapproved. The Lite OLED alone displays menus. No onboard SD, haptics, quotes or downloadable packs.

## Proposed 4 MiB flash allocation

| Region | Start | KiB |
|---|---:|---:|
| Boot and partition metadata | 0x000000 | 36 |
| NVS | 0x009000 | 20 |
| OTA metadata | 0x00E000 | 8 |
| ota_0 | 0x010000 | 1920 |
| ota_1 | 0x1F0000 | 1920 |
| Reserved | 0x3D0000 | 192 |
| Total | | 4096 |

Budget for zero PSRAM. The tentative 128 × 64 single-bit display frame uses 1024 bytes, a five-row copy buffer would take 85 bytes and one storage chunk 128 bytes. Require device linker, heap and stack measurements with Wi-Fi and BLE active. Confirm the OLED controller and real partition map before enabling drivers.

## Recovery and hardware handoff

No firmware image is authorized here. Reject mismatched hardware, edition, signature or SHA-256 and preserve NVS. A later loader must write only the inactive slot, reboot under supervision and mark it valid only after diagnostics pass. On failure restore the prior known-good slot. If neither boots, stop and request the approved Stage 08 recovery procedure. Never erase settings as a default.

Verify key polarity, orientation, power use, USB identification and rollback on a real board. Add measured MAC, chip, battery, memory, bus, self-test and CSV output in diagnostics. Display rendering, persistence, streaming and transport are pending. [UI schema](ui.schema.json) describes review state, independent of the serial identity protocol.

## Reversible joystick · C1

See the [shared input guide](../shared/README.md) for left and right mounting, orientation preview, accessible settings, input tests and remaining hardware work. The existing check script runs these regressions too.

## Embedded development build

The [ESP32-S3 USB console](../firmware/README.md) compiles this UI for the target chip using simulated control events. Continue to treat hardware drivers and physical tests as pending.
