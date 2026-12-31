> **SUPERSEDED (24 Dec 2026).** Kept as v0.6.0 history. Where it conflicts with `PocketPuh_Plan/CURRENT_PLAN_AND_RELEASE_GATES.md` (v0.7.0), v0.7.0 wins.

# Phase C · Firmware and factory tools

**First engineering review · Simulation only.** No image was written to a device. The shared [identify exchange](protocol/README.md) uses [fixed simulation records](protocol/fixtures.jsonl) so the desktop tool and both firmware teams can test against the same device identities before board availability.

| Role | First implementation | Next gate |
|---|---|---|
| 05 | [Pro UI](05-pro/pro.hpp) and developer diagnostics | Bind display and inputs, confirm memory use and verify recovery on the actual board |
| 06 | [Lite UI](06-lite/lite.hpp) with capability filtering | Test OLED, attach and detach behavior, real flash partitions and rollback |
| 08 | [Windows preflight](08-windows/README.md) with edition and checksum checks | Require actual USB identity, signed releases and a bench recovery test before implementing live writes |

## Verification

From the repository root, run `node tools/check.cjs`. Then run `pwsh -File phase-c/05-pro/check.ps1` and `pwsh -File phase-c/06-lite/check.ps1` with Zig on PATH. Run `python -B phase-c/08-windows/test_preflight.py` with Tkinter available. The C++ builds target the host. Keep the factory pass fields blank until hardware tests supply evidence.

## Dependencies

Use the [Phase B pin allocations](../phase-b/README.md) as proposals. GPIO assignments differ between editions even where dock signals match. Keep all hardware drivers inactive until board review. Stage 07 can use these records when Phase D is authorized. No updater, CDN, checkout or deployment has been activated.

## Second review · Reversible controls and recovery

Both simulation builds now use a [shared joystick controller](shared/README.md) and exercise both attachment sides and both rotations. The [integration tests](../verification/dock-ui.cjs) connect the electrical interlock model to both simulated menus. The [Windows recovery model](08-windows/recovery_sim.py) exercises interrupted writes, digest checks, rollback and successful activation using simulated slots only.

## Target-build handoff · 20 December 2026

[Pro and Lite development firmware](firmware/README.md) now runs the menu state machines on the ESP32-S3 compile target through the serial console. All eleven catalogue positions have simulation tests. The [Windows desk](08-windows/README.md) reads the two diagnostic frames, checks candidate files, exports pending QA records and rehearses recovery. Installation on devices, real drivers, signing and hardware commissioning are outside this verified build.

## 21 December · Input and file checks

Both [development targets](firmware/README.md) and host simulations now qualify neutral and directional or button inputs over multiple scans. Repeat with real users before finalizing thresholds. [Desk](08-windows/README.md) checks the actual image profile before both file review and simulated recovery. Its regression suite uses the compiled Pro and Lite binaries and rejects swapped files even when the operator chooses matching labels and supplies the file’s correct hash.

## Shared offline games · Phase C assignment for 05 and 06

Both editions must ship the same Games menu, game rules, difficulty options, input timing, scoring, help and pause screens. Use one shared C++ implementation in phase-c/shared. Stage 05 owns the shared logic and Pro color TFT renderer. Stage 06 owns the monochrome OLED renderer and parity tests. Agree on a common logical grid before implementation. Only rendering may vary by display. Keep the shared code independent of display drivers and usable without PSRAM.

| Proposed original game | How to play |
|---|---|
| Pocket Orchard | Move a basket left and right. Catch fruit and avoid stones. Finish a round after 30 drops. |
| Beacon Trail | Navigate a maze, light all three beacons and reach the exit. Count moves and offer an untimed mode. |
| Echo Steps | Watch a sequence of arrows, then repeat it with the directional controls. Each round adds one arrow. |

Use the same order and labels on both devices. Directions move or select, OK confirms and Back pauses with Resume, Restart and Exit. Provide a slower pace and repeatable instructions. Support host keys alone and either joystick orientation. Pause on controller loss and keep host control available. Require no brick, sound, color, network or account. Use distinct silhouettes, patterns and readable text on both displays. Pro may add color without conveying extra information.

Before acceptance, replay identical seeded input sequences on both host simulations. Compare state, score and menu focus at every step. Check clipping, inversion, pause and restart, both grips, disconnect and return to Home. Build both targets, measure resource use and run the integrated regression suite before any prototype order. Physical display and usability checks remain pending.

## v0.5.3 · 21 December · Adaptive animation

Both builds use [shared menu motion](firmware/README.md#adaptive-menu-motion--v053) with 30, 20 and 15 FPS targets. Clock-driven simulations cover interpolation, load, recovery, retargeting, idle and timer wrap. Display transfers and game rendering are pending. The 15–30 FPS target supersedes earlier animation targets across both editions.
