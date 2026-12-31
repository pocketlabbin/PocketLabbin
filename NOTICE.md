# Copyright and licences

Jäger firmware, app kit, simulator and desktop tools
Copyright (C) 2026 PocketLabs

SPDX-License-Identifier: GPL-3.0-only

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License, version 3, as published by the Free Software Foundation.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License in [LICENSE](LICENSE) for more details.

This covers every file here except the third-party parts below. It also covers the offline simulator: its sources here and the built page, published as `simulator.html`, except the font inside it. It covers the code, not the PocketLabs or Jäger names.

## Third-party parts in this source

| Part | Where | Licence |
|---|---|---|
| Mona Sans, Copyright 2022 The Mona Sans Project Authors, https://github.com/github/mona-sans | `firmware/font/font.woff2`, the bitmaps made from it in `firmware/src/ui_font.hpp`, and the simulator page | SIL Open Font License 1.1, [full text](firmware/font/font-licence.txt) |

"Mona" is a Reserved Font Name. A changed version of the font must use another name.

## Third-party parts used to build it

These are not in this source. The build tools download them, and parts of them end up in a built image.

| Part | Licence |
|---|---|
| Arduino core for the ESP32, https://github.com/espressif/arduino-esp32 | GNU LGPL 2.1 or later. Some of its libraries have their own licence |
| ESP-IDF, https://github.com/espressif/esp-idf | Apache License 2.0. Some components have their own licence |

Before a built image is published, its own list of parts and notices must be made from that exact build.
