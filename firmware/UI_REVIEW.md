# Jäger navigation review · 31 December 2026

## What a new player sees

Start on Play. Up and Down move the list. The big coloured card stays in the middle. Either OK or the centre of the pad opens it. Back returns to the previous choice. A picture, a verb and a shape change work together, so recognising a choice does not depend on decoding an acronym or identifying a colour.

The gamepad leads to games. The magnifier leads to six tools. A brick with studs leads to attachments. The remaining choices are Settings and Help. Advanced settings are under More. A 600 ms bear splash replaces the rotating quotes. Technical names stay in contextual help in the simulator. Keep demo status on unimplemented features.

## Evidence and design choices

- A paper on preschool icon design recommends visible shapes that resemble familiar objects and fit the intended action. The gamepad and brick are our application of those principles. Whether a child recognises the magnifier as Explore still needs testing. [Icon Design Principles for Preschoolers](https://www.sciencedirect.com/science/article/pii/S1877042812050045).
- A spatial navigation experiment found that animated viewpoint changes can help people maintain a mental map. Here the list moves vertically and deeper pages slide left. Back reverses that movement. We chose 200 ms for a row and 180 ms for a page. Those durations are design choices for this display. [University of Maryland study](https://www.cs.umd.edu/projects/hcil/jazz/learn/papers/CS-TR-3964.pdf).
- The simulator uses activation on click, labelled controls and visible focus. A first visit honours reduced motion, including when local storage is blocked. Saved device settings win on return. Check targets, cancellation and motion separately. [W3C target size](https://www.w3.org/WAI/WCAG22/Understanding/target-size-minimum.html), [pointer cancellation](https://www.w3.org/WAI/WCAG22/Understanding/pointer-cancellation.html) and [animation from interactions](https://www.w3.org/WAI/WCAG22/Understanding/animation-from-interactions.html).

## Local checks

- The shell suite exercises both palettes, all six tool menus and 24 examples, three games, both stick rotations, 1,000 wrap cycles, immediate reversals, 416 overlay combinations and 5,000 mixed input and timer checks.
- Added cases for the lock behind a notice, sample card visibility, joystick control of Quick and Wi-Fi state, duplicate Help, Power saving copy and OS motion preference. These are simulated controls.
- Edge screenshots reviewed at 1280 × 800 and 844 × 390. Also checked 320 and 390 CSS pixel widths in narrow frames. Browser click replay covered Play, Back, joystick identification, opening its detail and detaching it.
- Four PlatformIO images built. The updated main image occupies 388,480 bytes of a 3,145,728-byte slot on 8 MiB flash. All nine host suites, image and partition checks, 5,495 brick-link checks and eight update simulations passed on the local review build. No upload or flash operation.
- Keep the generated simulator self-contained. Regenerate from the tested source using [the build notes](UI.md). The firmware preview uses the real C++ renderer. The normal image still leaves outputs inactive.

## Before calling it child-tested

With an adult present, offer the simulator without a tutorial. Ask the child to start a game, go back and try another, find the brick, and return home. Record where they hesitate, need a hint, activate the wrong thing or cannot recover. Check icon recognition before reading labels aloud. Repeat on the real controls only after the hardware gates close. No child testing has taken place.

On the bench, check repeated inputs, contact bounce, held keys through wake, sunlight readability, frame tearing, interrupted attachment and missed safety polls. Measure the 64,800-byte frame allocation, largest free block, stack headroom and longest interval between serviced tasks while animating. Flash size alone cannot establish runtime headroom. [Espressif heap diagnostics](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/heap_debug.html) and [watchdogs](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/wdts.html).
