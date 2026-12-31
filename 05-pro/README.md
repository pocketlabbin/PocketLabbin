> **SUPERSEDED (24 Dec 2026).** Kept as v0.6.0 history. Where it conflicts with `PocketPuh_Plan/CURRENT_PLAN_AND_RELEASE_GATES.md` (v0.7.0), v0.7.0 wins.

# Pro firmware · C0 host simulation

From this folder, run `pwsh -NoProfile -File check.ps1` with Node and Zig. The script uses Zig on PATH or the adjacent simulator toolchain. It builds a WebAssembly test module for Node in ignored build storage. No board connection is needed.

## Controls and display

Start on Home. Up and Down cycle through the eleven entries listed in [pro.hpp](pro.hpp). OK opens the selected card. In Settings press OK again to toggle theme. Back returns home. Help opens a contextual card and Back restores the previous screen. Hold Back or Down during startup for developer mode. OK there requests a USB log. The simulated row follows the historical factory CSV format with all test and pass columns blank.

Proposed LVGL adapter for a provisional landscape 240 × 135 display uses rows 0–19 for status, 20–109 for menu or wrapping help text and 110–134 for actions. Read foreground and background from Ui and use #C81D4E for the boot accent. Bind a physical long center press to Help, test button debounce, and render developer mode in monochrome. Clock, battery, radio, chip ID, MACs, memory, sensors and cutoff stay unavailable until measured. Never present missing readings as valid zeroes.

## Planning ceilings

- For an 8 MiB device reserve 256 KiB for boot, partition records, OTA state and settings. Allow two 3 MiB application slots and 1,792 KiB for resources and logs. Validate alignments against the actual partition table.
- Two 240 × 20 RGB565 display strips require 19,200 bytes. Provision 64 KiB for UI state, stacks and scratch in addition to these strips. Measure actual internal memory headroom during radio and audio operation.
- Of the planned 8 MiB PSRAM, tentatively cap assets at 2 MiB and streaming buffers at 1 MiB. Keep the balance unallocated pending device profiling.

## Verification boundary

The test exercises menu wrapping, help return, theme, boot keys, CSV shape, and exact canonical [identify frames](../protocol/fixtures.jsonl) with LF or CRLF. The simulator only accepts the exact serialized request. Replace fixture identity with device readings and a bounded JSON decoder before integrating USB or BLE. Board drivers, LVGL rendering, signed updates, rollback, mesh, media, brick services and hardware tests are pending. Keep dock power and radios disabled for this retired Pro board. See the [J�ger firmware](../firmware/README.md) for current work. Do not flash this test module.

## Reversible joystick · C1

See the [shared input guide](../shared/README.md) for left and right mounting, orientation preview, accessible settings, input tests and remaining hardware work. The existing check script runs these regressions too.

## Embedded development build

The [ESP32-S3 USB console](../firmware/README.md) compiles this UI for the target chip using simulated control events. Continue to treat hardware drivers and physical tests as pending.
