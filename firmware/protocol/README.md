# Item 104 · proto_v1 discovery simulation

Run `./check.ps1` from the firmware folder. [Fixtures](fixtures.jsonl) contain complete request and reply lines. Lines 1 and 3 are requests. The remaining lines are possible replies. [Request](request.schema.json) and [reply](reply.schema.json) use JSON Schema draft 2020-12. The offline test checks only the schema keywords used here. Structural validation alone does not check byte ordering, framing, identity provenance, the serial's check digit or power qualification.

## Read-only query profile

| Send exactly one line | Result |
|---|---|
| `{"protocol":"proto_v1","op":"identify"}` | Edition JAEGER, development serial, firmware, chip and active slot. Same fields as the first USB console greeting. |
| `{"protocol":"proto_v1","op":"discover"}` | Edition JAEGER, simulation true and a single qualified brick or null. Null means no qualified identity is available. |

- Use the shown key order, casing and ASCII literals with no whitespace or escaping. End with LF. CRLF is also accepted. The 512-byte maximum includes the terminator. Replies use LF. A request produces at most one reply. Match exactly the pending operation and reject an unexpected reply. No multiplexed request IDs.
- Each link owns a parser, timeout and discard state. The simulation assumes ordered reliable byte delivery. USB chunks carry up to 64 bytes, BLE up to 20. These are test choices, independent of actual USB packet sizes or any future BLE negotiation. Responses may be split anywhere, including before LF. The sink must copy synchronously. There is no retry queue, link encryption, radio stack or live device session here.
- Call `tick` on a shared monotonic unsigned millisecond clock even while idle. A partial line expires 1,000 ms from its first byte, including across wrap. A terminator at that exact deadline is late. Timeout emits `timeout` once. A missing buffer with a positive length or a chunk over the link limit emits `invalid_frame`. After either error the link ignores input through the next LF without further errors. Send a separate LF before retrying, or disconnect and discard queued bytes. Zero-length chunks service deadlines without supplying bytes. A disconnect resets just that parser.
- A NUL or oversized line is rejected at LF with `invalid_frame` unless timeout wins first. Blank, unrecognized or noncanonical commands return `invalid_command`. An oversized response is replaced by `frame_too_large`. No rejected input is echoed.

The host test checks compact reply text against fixture key order, rejects duplicate keys and verifies the operation against the pending query. These checks supplement JSON Schema. The final fixtures cover the oversized-frame fallback, slot 1 and the largest allowed brick serial and current.

## Discovery boundary

Both links consult the same [item 102 interlock](../src/safety.hpp). External simulation events supply fresh Hall samples, the brick's hello identity and matched ping replies. Queries have no command for injecting events. Discovery checks deadlines when the terminating LF arrives: the Hall sample must be at most 100 ms old and the last hello or ping reply at most 2 s old. Incomplete startup, stale replies, cutoff and removal all return null. `serial` is the code printed on the brick, such as `JS-0000513-2`; `max_ma` is the brick's declared maximum. `rfid125` identifies the reader, never a tag or tag operation.

The development console still supports its separate menu simulator and startup greeting. Its simulated menu selection is never proof of attachment. Without a qualified controller the console always answers null to discovery. The two read-only host endpoints in `tests/transport.cpp` accept neither menu commands nor unsolicited greetings. The item 105 simulator accepts the canonical JAEGER development identity. No edition fallback, flashing permission or firmware authenticity is implied by a successful identify reply.

## Dock link · protocol version 2

Founder decision, 30 December 2026: the Jaeger-to-brick UART protocol replaces the DOCK4 codec, and every brick has a serial number. The codec and Jaeger side are [`src/brick_link.hpp`](../src/brick_link.hpp), bound to the safety controller by [`src/dock_link.hpp`](../src/dock_link.hpp). The brick side is [`src/brick_side.hpp`](../src/brick_side.hpp). 115200 baud 8N1. Frame: `A5, length, type, sequence, data (0 to 96), CRC-8 (polynomial 07, over length to data)`. A reply has type + 0x80 and the same sequence.

Hello reply, 12 data bytes: version 2, brick type (1 joystick, 2 RFID/NFC reader, 3 radio), firmware major, minor, max mA (low byte first), radio on, 0, serial (4 bytes, low byte first, 1 to 9999999). A brick that still sends the 8-byte version 1 hello is cut.

Power and timing: 200 ms of Hall proximity, then power and 10 ms settle. Hello 20 ms after that, repeated every 50 ms, cut at 250 ms. Ping every 500 ms, cut after three misses. The Hall sensor is sampled every 10 ms and cuts after 100 ms without a sample or as soon as it clears. After any cut the sensor must clear, the cutoff be acknowledged and a retry made. The serial is read once per power-up; a swap is caught by the Hall sensor, not by ping. A serial does not prove a brick is genuine. No UART driver or power output exists yet.

### Joystick and tag messages (31 December 2026)

| Type | Direction | Data |
|---|---|---|
| `14` Read | Jaeger to reader brick | Mode: 0 off, 1 125 kHz, 2 NFC, 3 both in turn. The reply is one status byte, 0 for OK |
| `21` Stick | Joystick brick to Jaeger | x, y (two bytes each, signed, low byte first, -1000 to 1000, positive y towards the top), buttons (bit 0 A, bit 1 B, bit 2 stick press) |
| `22` Tag | Reader brick to Jaeger | Band (1 125 kHz, 2 NFC), type, ID length, ID. 125 kHz: type 0, 5 bytes. NFC: type is the tag's SAK byte, 4, 7 or 10 bytes |

Stick and Tag have sequence 0 and no reply. The stick is sent every 20 ms, also when nothing changes, because the shared joystick code needs three equal samples over 40 ms and lets go after 140 ms. Its buttons are 0 none, 1 accept, 2 back, so the Jaeger adapter must drop stick press and A with B, or give them a meaning. Stick traffic does not replace ping replies.

Reading is off after every power-up. The brick turns both fields off when it has heard nothing for 1.5 s. Jaeger ignores tags from the moment it asks for a change until the brick confirms it. There is no message to write, unlock, copy or imitate a tag, and none may be added.

Both sides here agree on these choices, still unproven on hardware: length counts data bytes only; CRC starts at 0, no reflection; the ping reply is radio on and state; other replies time out after 500 ms and a scan after 60 s.
