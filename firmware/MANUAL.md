# Jäger · simulation manual

This is an offline development preview. Leave hardware disconnected. Charging, live display, physical controls, transmissions, flashing and orders remain on hold.

## Explore the display

1. From the firmware folder run `./check.ps1` in PowerShell with the [local tools](README.md#repeat-locally) and Python 3.10. Open `build/preview/index.html` locally. The page contains its renderer.
2. After the bear, home shows Play, Explore, Bricks, Clock, Settings and Help. Up and Down move, OK or Centre opens, Back goes back. On the keyboard use the arrows, Enter and Escape. H shows help for the selected row.
3. Explore holds six tools. A yellow Demo badge means fixed examples: nothing is received, sent, connected or saved. For authorised testing only.
4. Settings has the everyday choices. Clock has a timer, a stopwatch and a die; they keep running while you look around, and Restart clears them. More holds the time zone (16 fixed offsets), region, updates and other technical ones. Choices survive Restart where browser storage is available. Update and reset do nothing yet.
5. Play has Pocket Orchard, Beacon Trail and Echo Steps. Pick a speed with Left or Right, then OK. Back pauses.
6. Under Attach a brick choose Joystick or RFID + NFC. OK opens it and Back returns. Removing a joystick pauses the game. The card reader shows an invented ID. Under Simulator options, try Unknown ID, Poor fit or Overcurrent. See the [control map](UI.md).

## Rehearse an update

Run `py -3.10 -B simulation/test_update.py -v` from this folder. The tests create temporary in-memory devices. They do not modify the preview or a connected device. A skipped reviewed-build test means no local image review is present. The [build-only checks](README.md#repeat-locally) generate it. Require a passing run with no skips for evidence against the local application. See [recovery](RECOVERY.md) for failures.

## Try the system previews

Double-click build/preview/index.html and wait for the home menu. Press Q for quick settings, move with Up and Down, change a value with Left, Right or OK and return with Back. Brightness and power saving share Settings. Volume, lights and radios are simulator controls only. Press C to unlock. Use Find a tool to open a tool or the attached brick, including after choosing Back Later. The arrows cycle through matches.

Choose Prototype USB for the actual board configuration. To see the mock power sequence, press 20%, 10% and 5%, then Restart. More system screens includes sleep, a simulated update percentage and restart. A key wakes the sleeping preview. The six-entry History is temporary. Future charger states are illustrations, never a reason to connect a battery.
