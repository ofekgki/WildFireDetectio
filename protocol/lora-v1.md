# WildFireDetection LoRa v1

One binary packet per raw LoRa frame. Use explicit radio length and enable hardware payload CRC. Reject frames with radio errors before decoding. CRC detects accidental corruption and provides no sender authentication. No extra software CRC, padding, JSON, delimiters or optional fields. All multi-byte integers are big-endian. Offsets start at zero.

## Shared header (20 bytes)

| Bytes | Encoding | Meaning |
|---|---|---|
| 0–1 | 57 46 hex | ASCII WF |
| 2 | u8 | Version 1 |
| 3 | u8 | 1 telemetry, 2 heartbeat, 3 ACK |
| 4–9 | 6 bytes | Original node's nonzero unicast factory MAC, same order as the 12 hex digits on screen |
| 10–13 | u32 | Boot counter, 1 through 4294967295 |
| 14–17 | u32 | Sequence, 1 through 4294967295 |
| 18 | u8 | Remaining relay budget, 0 or 1 |
| 19 | u8 | Relays already traversed, 0 or 1 |

Bytes 4–17 form the message ID. The sender must reserve a new persistent boot counter before sending after startup, start sequence at 1 and increment it across all types. Reserve another boot value before sequence rollover. Stop on counter exhaustion or persistence failure. Reprovision safely after storage loss to avoid reusing IDs. Retries reuse the original ID and body. Generating counters is separate from this codec.

Broadcast directly with TTL 1 and hops 0. A relay may forward once with TTL 0 and hops 1, preserving all other bytes. A receiver can consume TTL 0 but must never forward it. Suppress duplicate processing by message ID. The sum of TTL and hops must be 1. Forwarding and retry scheduling are outside the codec.

## Required payloads

**Telemetry (01, 25 bytes total)**

- Byte 20 is status. 0 means normal, 1 means outside configured range, 2 means sensor error.
- Bytes 21–22 are signed two's complement temperature in tenths of °C (wire range −3276.8 to 3276.7).
- Bytes 23–24 are unsigned relative humidity in tenths of a percent (0 to 1000).
- For a successful sample, round each reading times ten to the nearest integer. Set status 1 for sample.out_of_range. Preserve the numbers for display but flag them as unverified. For a failed read use status 2 and four zero bytes. Never convert NaN to an integer or interpret these placeholders as a measurement.

Example based on the bench reading, with illustrative counters:

    57 46 01 01 | 10 BD A3 5B 84 48 | 00 00 00 01 | 00 00 00 2A | 01 00 | 00 01 13 02 5A

Node 10BDA35B8448, boot 1, sequence 42, direct, normal. 0x0113 = 275 → 27.5 °C. 0x025A = 602 → 60.2% RH. Separators and spaces are for humans only.

- Outside range, 53.0 °C and 60.2% RH — 01 02 12 02 5A
- Sensor error — 02 00 00 00 00

**Heartbeat (02, 25 bytes total)**

Bytes 20–23 are uptime in whole seconds (u32 modulo 2^32). Byte 24 is sensor health (0 unknown, 1 last read succeeded, 2 last read failed). Example for 300 seconds and a successful read — 00 00 01 2C 01.

**ACK (03, 34 bytes total)**

The header identifies the acknowledging node and its own message. Bytes 20–33 repeat the original 14-byte message ID. Example acknowledging node 240102030405, boot 2, sequence 7:

    24 01 02 03 04 05 00 00 00 02 00 00 00 07

Only accept an ACK matching a pending message. Never acknowledge an ACK. No fire alert type is defined in v1. A range warning alone does not indicate a fire.

## Validation

Drop without processing, forwarding or acknowledging if magic, version, type, exact length, IDs, relay counters, status, health, humidity or error placeholders are invalid. A successful decode only validates packet structure. No routing or device state is inferred.

Run the [known-vector tests](../tests/wf_packet_test.c) from the repository root:

    cc -std=c11 -Wall -Wextra -Werror -Ifirmware/include firmware/src/wf_packet.c tests/wf_packet_test.c -o /tmp/wil_packet_test
    /tmp/wil_packet_test
