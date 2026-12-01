# Proposed CAN 2.0A telemetry protocol v1

Standard 11-bit data frames, 8 bytes, classical CAN. IDs are illustrative and must be reserved with the DFR network owner before connecting to a shared bus. Bitrate TBD. No command receiver or safety-latch reset command is implemented or intended. Reserved bytes transmit zero.

| Byte | 0x520 heartbeat (5 Hz target) | 0x521 event (boot and changes) |
|---:|---|---|
| 0 | Version = 1 | Version = 1 |
| 1 | Live normalized BMS/IMD fault bits | Event sample fault bits |
| 2 | Faults observed since MCU boot | Changed bits; 0 = boot snapshot |
| 3 | Sticky diagnostic error bits | Error bits at event creation |
| 4 | Counter 0..8, wraps to 0 | Timestamp ms LSB |
| 5 | Reserved | Timestamp ms byte 1 |
| 6 | Reserved | Timestamp ms byte 2 |
| 7 | Reserved | Timestamp ms MSB |

Fault bits: 0 BMS active, 1 IMD active. These are normalized logical states, not raw pin voltages. Error bits: 0 TX enqueue failure, 1 capture queue overflow, 2 sampling resync/history may be incomplete, 3 CAN warning/error-passive/bus-off, 4 physical latch status unknown. The latter remains set in this revision. History resets on MCU reboot and **does not** report the hardware latch. Timestamp is MCU uptime (wraps after ~49.7 days), not vehicle time. Heartbeat counter increments when accepted into peripheral TX queue, not when confirmed on-wire; receivers should monitor gaps and timeout. Event timestamps are interrupt snapshot times, not guaranteed exact edge times; very fast changes can coalesce. No bus-off recovery policy beyond status reporting is implemented; agree on a vehicle-specific policy before integration.
