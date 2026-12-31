# Jäger app kit v1

Make a small app by editing data, without changing firmware code. This kit ships inside the PocketPuh checkout. Windows 11 needs the project's existing Node, PowerShell 7, Zig and the generated offline preview. If the preview is missing, run ../firmware/check.ps1 first.

From this directory in PowerShell

    node kit.cjs new tally
    node kit.cjs check tally
    node kit.cjs build tally
    node kit.cjs run tally

Edit apps/tally.json after the first command. Try kind counter, icon Check and one row such as ["Laps","Count each lap"]. Use the lowercase filename stem as the ID. New refuses to overwrite a file. Build compiles and smoke-tests a single-app WASM image. Run also opens its local simulator. After the splash, press OK to add, Left to undo and Back to exit. Reopen it under App kit. The output is ../firmware/build/kit/tally/index.html. No server is needed.

Try the supplied hello, timer and stick IDs. For stick, choose Joystick L and Back Later before moving a raw axis. A failed identification supplies no sample. Run `node kit.cjs test` for manifest and permission refusals.

## Include apps in an ESP32 build

Only the maintainer changes the registry. `node kit.cjs register hello timer stick tally` replaces registry.inc with those checked descriptors. Run ../firmware/check.ps1 then follow the short-drive build instructions in ../firmware/README.md. No arguments to register restores the three examples. Build only, never flash. Users cannot install files on a running board.

See [API](API.md), [design](DESIGN.md), [assistant rules](AGENTS.md) and the [starter prompt](PROMPT.md).
