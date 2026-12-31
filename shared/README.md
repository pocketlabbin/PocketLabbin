> **SUPERSEDED (24 Dec 2026).** Kept as v0.6.0 history. Where it conflicts with `PocketPuh_Plan/CURRENT_PLAN_AND_RELEASE_GATES.md` (v0.7.0), v0.7.0 wins.

# Reversible joystick · C1 simulation

Both host simulations share [the controller](joystick.hpp). The [test adapter](adapter.hpp) exposes the host input and settings API to a [common regression suite](check.cjs). Use the [attached usability checklist](../../phase-b/04-dock/usability.md) for actual comfort and fit review. No physical joystick, connector, hand trial or production driver has been verified.

## Use and recovery

Choose either mounting side. Keep the host screen upright. With the pod powered down, move it to the supported end and turn it half a turn in the screen plane if the stick needs to face outboard. Keep the keyed dock facing the same way. These are design targets for the cradle. Follow the approved hardware guide when a tested unit exists.

A qualified connection should show the side and orientation. If recognition fails, the controller asks for the orientation and blocks joystick input. The settings adapter can preview a side and angle, accept with the host OK key, cancel with Back or reset to automatic. The adapter provides short text for both displays. Confirm that moving up moves selection up. Release both buttons and center the stick to arm it. One gesture moves one menu item. Recenter to move again. On Pro, A opens the card and B returns home. On Lite, A shows help and B closes it. The host keys remain available without the pod.

## Implementation contract

- The dock service must validate identity and seating before calling connectStick. Lite also requires a recognized powered version 1 joystick descriptor advertising the Stick capability. Pro currently assumes a validated simulator attachment. A real service must supply those checks. Detach, power loss, descriptor replacement and reboot must invalidate pending input before a subsequent session. Pass the returned session ticket with every sample. Discard queued events on detach.
- Side 1 is left and 2 is right. Turn 1 is upright and 2 is 180°. Side information alone never reverses motion. A half-turn negates both axes. Buttons refer to logical switches A and B. Physical labels and firmware switch IDs must stay aligned after rotation. Horizontal motion is available to applications, while current menus only consume vertical steps.
- Supply normalized integers from −1000 to 1000. Positive X points right and positive Y up on the upright pod. Defaults are a 150-unit neutral window and 500-unit trigger. Increase the neutral window for tremor or lower the trigger for limited travel. Keep a minimum 50-unit gap. Buttons 1 and 2 are accepted only near center. Exact diagonals, invalid values and combined gestures require recentering.
- setStick accepts a manual side and turn, or two zeros for automatic. Flags 1, 2 and 4 invert X, invert Y and exchange A/B respectively. Reset with setStick(0,0,150,500,0). previewStick and confirmStick enable reversible orientation review while suppressing movement. Manual settings override detection until reset, so reconfirm after moving a pod. stickProfile and restoreStick expose a versioned 32-bit profile. Settings survive simulated reboots in memory. Physical nonvolatile storage, calibration, orientation detection, settings screen wiring, physical debounce validation and actual display feedback remain pending.

## Scan filter

The USB simulator treats each sample as a raw reading. A future dock driver should call qualified with the current attachment ticket, raw axes, button mask and a local monotonic millisecond timestamp. Dispatch the same reading to navigate only on a true result. The low-level sample and onStick entry points consume already qualified events, so existing event-level tests keep their meaning. Feed expire from the control loop even if no data arrives.

- **Rest first.** Three distinct readings covering at least 40 ms inside the configured center window with both buttons released arm input. At the proposed 20 ms sampling period this takes three consecutive readings. A one-frame release after a press cannot rearm.
- **Hold one direction or button.** Apply the same dwell to one consistent gesture. Movement can vary in magnitude while remaining in the same directional band. Opposite inputs, neutral or readings between center and threshold interrupt the streak. The smaller axis must not exceed 75% of the larger one. In stick-only mode horizontal select and Back gestures additionally require the other axis inside the center band.
- **Recover safely.** An ambiguous diagonal, simultaneous movement and button, malformed frame, host key, profile change, new connection, loss of seat or gap over 140 ms requires neutral again. Input stays available on the host keys. Timer arithmetic uses unsigned 32-bit differences to tolerate rollover.
- **Tune with people.** The timing and directional bands are initial simulation choices. Measure accidental selections, missed presses, sustained comfort and task time on both grips with a range of thumb mobility and tremor. The algorithm rejects transient input but cannot distinguish sustained noise from deliberate movement. Validate real sensor calibration, polling, contact bounce and latency before enabling hardware.

## Regression

Run each edition's check.ps1 with Zig available. The common tests exercise both mounting sides and rotations on each edition, manual preview, cancel, reset, profile round-trip, invalid preferences, neutral arming, trigger thresholds, held and ambiguous input, button remapping, menu navigation, detach, stale samples, developer-mode lockout and reconnection. These checks use native C++ logic compiled to WebAssembly for the host.

## Limited reach

The simulation exposes stickOnlyMode(true) for menu-only use with a connected pod. Center and release after switching. Move vertically to navigate, horizontally right to select and left to go back. Return to center between actions. Slanted horizontal gestures outside the neutral band do nothing. Detaching restores normal horizontal movement. Do not enable this mapping for analog applications or treat a direction as consent for a destructive action. The physical settings UI still needs implementation and user testing.
