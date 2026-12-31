# First board rehearsal · no charger

**Current hold.** This document describes a future supervised bring-up. No board, battery, USB cable, programmer or external supply may be connected under the current project authorization. The first two boards omit the charger. USB VBUS must not be assumed to power the board. Do not bridge the empty input resistor or use a cell as a bench supply.

## Before a bench release

1. Match the approved schematic, board revision, netlist, fitted bill and assembly photos. Check polarity, shorts, connector contact order, solder bridges, regulator orientation and the antenna clearance. Verify U5, F1, TS1, RIN1, TH1, R9–R11, C7 and C8 are absent. Hold if a part or rail differs.
2. Run check.ps1 and build.ps1 from the firmware instructions. Preserve hashes for the exact 8 MiB S3 default image, bootloader, partition table and initialization data. Use the build-generated offsets for the same revision. A standalone OTA application binary cannot initialize a blank board.
3. Obtain the board lead's reviewed supply entry, voltage, current limit, rail tolerances, cutoffs and test-point map. All remain pending. Do not guess them. Confirm independent power removal, reset states and backfeed checks before releasing any bench step.

## Only after separate bench and flash approval

1. Leave the cell, dock, screen and optional loads disconnected. The reviewer checks the unpowered rail resistances and USB isolation first. Using the signed-off current-limited fixture, verify supply draw, regulator output and inactive enables before connecting the data host. Stop and remove power on an unexpected level, heat or current.
2. Verify the GPIO0 strap circuit against the approved schematic. For ROM download, hold GPIO0 low through reset, release it and verify the expected S3 USB device and flash capacity. The Back switch shares the boot path through a diode. Verify it electrically before relying on it. GPIO19 and GPIO20 belong to native USB. See [Espressif boot selection](https://docs.espressif.com/projects/esptool/en/latest/esp32s3/advanced-topics/boot-mode-selection.html) and [USB Serial/JTAG](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-guides/usb-serial-jtag-console.html).
3. With the approved Espressif workflow select only the verified device, matched boot files and default image. Compare each address, hash and size with the approved build record. Stop on any mismatch. Write only approved regions, verify readback, release the boot strap and reset normally. The project's simulated flasher performs no write.
4. Wait through the three-second inactive startup. Confirm a unique development identity, proto_v1, JAEGER, S3, 8 MiB, no PSRAM and the expected OTA slot. Verify enable levels on the bench before peripheral tests. GPIO34 is reserved for CHG_N and cannot establish charging, completion or temperature on this build. No radio, dock power or charge test is included. Record actual measurements and any deviations. A blank display is expected from the diagnostic console.
