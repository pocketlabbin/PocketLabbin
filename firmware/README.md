# Jäger B1 firmware · item 101

**Build and host simulation only. Hold flashing, power-up, charging, transmission and orders.** The [B2 thermal hold](../../phase-b/05-pocketpuh/B2_THERMAL.md) remains in force. Neither cut-off nor any of the eight supervised checks has been verified here. The provisional screen and brick schematics are unresolved.

## Build evidence · 28 December 2026

PlatformIO 6.2.0 with espressif32 6.10.0 and Arduino. Only `pocketpuh` is a default. B1 uses ESP32-S3-MINI-1-N8, 8 MiB flash, no PSRAM. This supersedes the N8R2 assumption in the [upload draft §6](../../phase-b/05-pocketpuh/FIRMWARE_UPLOAD.md). The board profiles select compilers and memory layouts only.

| Image | Chip | firmware.bin bytes | Static RAM bytes | One OTA slot, bytes |
|---|---|---:|---:|---:|
| pocketpuh | S3 | 291792 | 19420 | 3145728 |
| test-jaeger | S3 | 275120 | 19100 | 3145728 |
| test-joy | C3 | 258048 | 13960 | 1310720 |
| test-rfid | C3 | 258048 | 13960 | 1310720 |

S3 uses `pocketpuh.csv` with OTA data at 0xe000 and equal slots at 0x10000 and 0x310000. C3 prototype diagnostics use the framework's 4 MiB default table. All four binaries passed header, digest, slot fit and compiled partition checks. Item 108 models update and rollback on the host. Bootloader behavior remains unverified.

Read [the first-board rehearsal](FIRST_BOARD.md) before planning a bench session. The hold remains active.

All 33 [B2 GPIO assignments](../../phase-b/05-pocketpuh/pins.csv) matched `src/pins.hpp`. Both S3 programs request DOCK_EN, IR_TX, PIEZO, LCD_BL and KEY_BL (33) low, CC1101_CS and LCD_CS high before waiting three seconds. C3 applications leave GPIO untouched. No peripheral buses, wireless stack, tag operations, ID programming or active output tests are enabled. USB uses native CDC. ROM boot, reset, brownouts, external pulls, real voltages and potential glitches remain unmeasured.

The default image now retains the UI renderer, menu input, boot and dock identification code. The build verifies four defined ELF entry points and checks UI strings in the image. The console leaves the physical screen inactive. One 240 × 135 RGB565 frame needs 64,800 additional bytes at runtime. Static RAM is not peak use. B2 v3 leaves the charger unfitted and reserves GPIO34 for status only.

## Console

The default keeps the development JSON simulator, with JAEGER identity and legacy menu logic. The item 103 colour shell runs separately in the host preview. Only simulated joystick and LF reader selection remain. Item 105 checks the JAEGER development identity.

Test images accept one lowercase command per line over USB serial at 115200 (LF or CRLF). Invalid lines fail. Readings never enable power.

| Command | Scope and response |
|---|---|
| id, safe | All. Development serial from the read-only factory MAC, chip family, flash, available PSRAM and numeric reset reason. Zero available PSRAM is expected and does not prove physical absence. Safe reports software intent only. Dock 0 V and inactive loads still need independent measurement. |
| keys | Jäger. Start released, then press and release all seven keys once in any order within 30 s. Five consistent samples at 5 ms intervals. Held, simultaneous, duplicate or missing keys fail. |
| seat | Jäger. Read active-low Hall on GPIO3 with dock off. Low indicates a magnet only. Identification needs the hello reply. |
| batt | Jäger. GPIO1 at 6 dB (ATTEN2), ADC mV and nominal threefold estimate from the B1 divider. Reject zero or readings above 1600 mV. Meter comparison pending. No cell authorized. |
| ir-rx | Jäger. Wait up to three seconds for one standard NEC frame on GPIO48. Report address and command only after timing and inverse-byte checks. Timeouts, repeats, other formats and partial frames fail. Polling can miss edges. No IR transmission. |
| screen, light | Blocked pending J2 connections and supply compatibility. No pattern or brightness test. |
| radio-id, radio-rx, ir-loop, beep, dock | Blocked pending board review. Radio stays deselected. No power switching or cut-off claim. |
| id-read, id-write, stick, card | ID access blocked on all diagnostics. Joystick and read-only RFID probes blocked on their respective C3 builds pending schematics. No brick pins assumed. |

IR timing follows [Espressif's NEC receive example](https://github.com/espressif/esp-idf/blob/master/examples/peripherals/rmt/ir_nec_transceiver/main/ir_nec_transceiver_main.c). The first low pulse allows an extra millisecond for polling. Verification used synthetic inputs only. See [PIN_CHECK, ADC limits](../../phase-b/05-pocketpuh/PIN_CHECK.md#adc-limits) for divider and attenuation assumptions.

## Repeat locally

From this firmware folder with Node, Zig 0.17.1 and the existing PlatformIO environment. Set ZIG_EXE if Zig is outside PATH and WinGet. The host suite uses WebAssembly mocks for GPIO, clocks, ADC and serial. It checks inactive startup, a failed preload, malformed commands, key sequences, ADC boundaries, blocked commands and the JSON simulator.

~~~powershell
& ./check.ps1
if ((Get-PSDrive P -ErrorAction SilentlyContinue) -or (subst | Select-String '^P:')) { throw 'P occupied' }
subst P: (Resolve-Path ../..).Path
if ($LASTEXITCODE) { throw 'Mapping failed' }
try {
    & P:/phase-c/firmware/build.ps1
} finally {
    subst P: /D
}
~~~

The build script selects all four images explicitly and writes sizes and hashes to ignored `build/image-review.json`. Neither script flashes hardware.

## Item 102 · simulated load and dock control

Run `./check.ps1` for all host suites, including `tests/safety.cpp`. Only the seat comparison in `src/safety_limits.hpp` is shared with the diagnostic image. The controller has no hardware adapter. No grants operate a load or authorize radio use. B2 charger holds remain independent.

The [pin and power review](../../phase-b/05-pocketpuh/PIN_CHECK.md) defines the windows, timings and load combinations. The [technical sheet](../../PocketPuh_Plan/spec-sheets/POCKETPUH_TECHNICAL.md) separates continuous and peak draw. The [catalog](../../PocketPuh_Plan/BRICKS.md) lists the bricks. The B1 pin header remains the source of GPIO numbers.

### Controller contract

- Use one persistent `safety::Controller` per simulated host. Serialize calls with current unsigned 32-bit millisecond timestamps. Call `tick` independently of bus traffic, including when a reply never comes. Use only fresh ADC samples taken at the call time. Timeouts use unsigned subtraction and require service within one counter revolution. Exact deadlines are inclusive. Discard queued events before a simulated reboot. Nonzero tickets and tokens are unique per boot and exhausted counters refuse further grants.
- `acquire` returns a ticket or zero. Network covers Wi-Fi or BLE together. Network, CC1101 transmit and IR transmit are mutually exclusive. Receive can coexist with IR or a heavy brick, and blocks network, CC1101 transmit and identification. Call `stop(now, load, ticket)`, then `stopped(now, load, ticket)` only on actual stop confirmation. Both calls check deadlines, even on invalid tickets. An acknowledgment can release only a reservation already awaiting confirmation before the call. A missing confirmation keeps the reservation.
- Feed `seat` samples every 10 ms or faster during the 200 ms off-window qualification. A longer gap restarts the dwell. Power is requested only after all other loads have stopped. During identification the unknown brick reserves the full budget. After at least 10 ms a fresh powered sample must pass. Then `docklink::Dock` sends hello, and a valid hello reply calls `hello`. The whole startup must finish within 260 ms of power request. The sample gap and timeouts are conservative simulation choices pending bench timing.
- In Ready, refresh the seat at least every 100 ms. A matched ping reply calls `alive`, at least every 2 s. The model uses the brick's declared maximum draw, allowing network up to 50 mA, other heavy permits up to 150 mA and reserving the permit for larger draws. No current or rail-voltage measurement exists here. Approval depends on honest declarations and external protection.
- Call `fault` immediately on a seat interrupt, latch fault, failed transfer or missing power. Use `removed` only for confirmed physical removal, which additionally releases the ID lock. Both revoke power intent and return both lines to inputs. A powered dock stays in Cutting until `stopped(now, Load::Dock, ticket)` confirms cutoff. Never infer that a cutoff request physically succeeded.
- Fault, unplug, explicit dock stop and powered qualification failure leave the dock Inhibited once off. Seat samples cannot restart it. After the fault clears and every other load has stopped, explicitly call `retry(now)` once. Success permits a fresh 200 ms qualification. Never call retry from the sample loop. Ordinary out-of-window readings or gaps during unpowered debounce only reset the dwell.

### Brick identity

Kind (1 joystick, 2 reader, 3 radio), serial 1 to 9999999 and maximum mA 1 to 300, all from the hello reply. They stay fixed until power is cut: a different identity cuts power. Wire format, timing and limits are in [protocol](protocol/README.md). It proves nothing about who made the brick.

## Item 103 · colour shell

[Screen map, tokens and offline preview](UI.md). Run `./check.ps1`, then open `build/preview/index.html`. The interactive shell runs on the host only. The device-side console and all hardware holds remain unchanged.

## Item 104 · read-only protocol simulation

See [USB and BLE framing, schemas and fixtures](protocol/README.md). The host harness uses the same console encoder and item 102 qualification logic. The updated default image measured 269488 bytes with 19420 bytes static RAM. Diagnostic sizes were unchanged from item 101. All four local builds and partition checks passed. No live BLE transport is included.

## Item 108 · host update and recovery

Read the [operator manual](MANUAL.md), [developer reference](DEVELOPER.md) and [recovery guide](RECOVERY.md). Python 3.10 runs the memory-only update tests as part of the host suite. No bootloader operations, flash writes or update endpoints exist in this model.
