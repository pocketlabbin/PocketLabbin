# Developer reference · B1

| Item | Interface and boundary |
|---|---|
| 101 | [Firmware notes](README.md) cover the default and three diagnostic builds, pin comparison, inactive levels and held tests. B1 is ESP32-S3-MINI-1-N8 without PSRAM. |
| 102 | `safety::Controller` owns simulated load permits and dock qualification. Only a fresh Ready snapshot can expose a brick. |
| 103, 106, 107 | [Colour shell](UI.md) draws RGB565 frames in host memory. The renderer and games have no external output adapters. |
| 104 | [Read-only queries](protocol/README.md) support identify and discover. Neither stages updates. |
| 105 | [Desktop simulator](../08-windows/README.md) checks a local build review. Its single boot decision is split into trial boot and explicit confirmation here. |
| 109.2 | [Reading and navigation](UI.md#item-1092--reading-and-navigation) use the generated website font. `src/reading.hpp` measures and draws wrapped rows and computes elapsed-time offsets. The host checks both palettes, tool shortcuts, key focus, wrapping and preference reloads. |

The host adapter stores `Shell::preferences()` as a decimal string under `jaeger.preview.settings.v1`. Bits 28–31 hold the version tag 5. The original 13 settings use two bits each, beginning with Theme in the low pair. Bit 26 is a retired start-up option: old records load and the bit is dropped. The menus reorder rows through `easy` and `extra` in `src/catalog.hpp`; the saved order stays the same. `Shell::restore` validates every choice before committing any. Change the version and storage key if existing choices are reordered or redefined.

## Item 108 · simulation/update.py

The harness supplies a trusted known-good baseline, canonical identity, immutable settings bytes and a frozen Approval containing the expected byte count and complete SHA-256 digest. The model reuses item 105 development image checks. `Approval.reviewed_build()` snapshots the pocketpuh row from the four-image build record. The record is a **local test trust anchor**. It does not authenticate a release. Never derive approval from a candidate or trust a manifest supplied alongside an untrusted binary. Production still needs authenticated release metadata, protected storage, version policy and bootloader validation.

Slot capacities come from the desktop constant and are tested against `pocketpuh.csv`. Each slot holds 3 MiB. Offsets are 0x10000 and 0x310000. OTA metadata and NVS are modeled as separate state. There is no NVS serialization, physical sector model or durable journal.

- Construct `Update(identity, approval, baseline, settings)` once per simulation. Supply the decoded item 104 identity from a trusted harness. The example baseline is synthetic and independently trusted for testing.
- `stage(image)` checks the confirmed baseline, immutable candidate, pinned digest, size and image structure. It invalidates the inactive slot's earlier confirmation before copying and verifies the copy before marking it pending. Settings survive by default. Only explicit `clean=True` requests clearing on successful confirmation.
- `boot()` checks both images before trial entry and returns a one-use opaque ticket. Return that exact object to the same simulation. Another instance's ticket cannot confirm a trial. During testing, `running` denotes the trial and `active` remains the confirmed fallback. A second boot before confirmation rolls back. There is no automatic timer. Simulate watchdog reset with another boot.
- `confirm(ticket, diagnostics_passed=True)` rechecks integrity and commits. The harness supplies the diagnostic verdict. Stale tickets cannot commit. Tickets are scoped to one object lifetime. Metadata transitions are atomic assumptions. No transport or preview command exposes this API.

## 109 verification on 29 December

Run check.ps1 to regenerate the offline preview. The suite includes 416 overlay cases, 1,000 attachment cycles and 5,000 deterministic mixed inputs. A 1,000-frame warm run measured about 0.012 ms per WASM render of a settled tool detail on this PC, excluding canvas copies and display I/O. The WASM Shell is 544 bytes plus 64,800 bytes per RGB565 frame. The four-target build and compiled partition checks passed. Before the app kit, pocketpuh used 19,420 static RAM bytes and the binary took 299,888 of 3,145,728 bytes per OTA slot on 8 MiB flash. Recheck after changing assets. Built-in pixel glyphs require no external asset partition.

The UI link roots retain the renderer and events. The diagnostic console does not drive a panel or operate a charger. Power events must follow controller cutoffs. Verify the actual hardware separately. The status pin alone cannot establish a full or paused state.
