> **SUPERSEDED (24 Dec 2026).** Kept as v0.6.0 history. Where it conflicts with `PocketPuh_Plan/CURRENT_PLAN_AND_RELEASE_GATES.md` (v0.7.0), v0.7.0 wins.

# proto_v1 · desktop fixtures

One UTF-8 JSON object per line, at most 512 bytes including LF. Test with a simulated USB serial transport. A host accepts an identity request only for protocol proto_v1 and op identify. A successful reply contains the same protocol and op, edition PRO or LITE, serial, firmware version, chip ESP32-S3 and slot ota_0 or ota_1. Report unavailable hardware data honestly. Do not use fixture serials on hardware. Require a matching edition and independently trusted firmware hash before a future flash. No erase, write, RF transmission, credentials or provisioning in this milestone.

The fixtures below are for menu and update validation only. Discovery over USB, BLE framing, signed manifests and rollback tests require later hardware work.
