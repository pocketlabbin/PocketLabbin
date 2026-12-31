# Version 1 interface

Each regular JSON file is at most 4 KiB. Only the eight keys below are accepted. An ID starts with a lowercase letter and can have up to 20 more lowercase letters, digits or hyphens.

| Field | Allowed value |
| --- | --- |
| api | 1 |
| version | Three dot-separated decimal fields each one to three digits |
| name | 1–16 characters |
| icon | Talk, Clock, Stick, Check, Game, Log, Sun, Fruit, Trail or Echo |
| kind | cards, timer, counter or stick |
| rows | 1–8 [label, description] string pairs |
| bricks | [] except ["joystick"] for stick |
| permissions | [] except ["simulated-stick"] for stick |

Names and row text use ASCII letters, digits, spaces, period, exclamation mark, question mark and hyphen, up to 16 characters per field. Blank text is refused. See apps/hello.json for a complete example.

## Events and state

The host implements start, key, draw and stop. Descriptors select bounded handlers. Start resets focus, dialog and elapsed time. Back closes a dialog or stops the app and returns to Apps. Centre opens the current help dialog. Cards use a wrapping list and OK opens details. Other kinds use the first row. Timer uses Up or Right to add five seconds and Down or Left to subtract five while stopped, from 5 to 250. OK runs or pauses, then restarts after expiry. Counter increments on OK, Up or Right and decrements on Left or Down within 0–255. Stick shows the last qualified simulated axis and clears on detach.

One private byte per registered ID holds timer duration or counter value. Browser persistence uses a per-ID localStorage key when available. Board state is RAM only. The registry holds at most 16 entries. There is no file loader or direct hardware API. Input samples pass the existing safety controller and joystick qualification. No radio, charger, power control or arbitrary callbacks.

Invalid host selection or row state closes the app. The schema cannot express loops or executable code. The host has no native crash isolation. A future executable plugin format would need a separate watchdog and recovery design.
