# CAN protocol v1

Provisional vehicle-network IDs; confirm arbitration allocation and bitrate with the network owner. Classical CAN 2.0A (11-bit ID), data frames, DLC 8, 500 kbit/s nominal reference target. Multi-byte values are little-endian. No inbound commands are accepted; PCB 2 is a diagnostic publisher only, including no remote reset or latch-control interface.

| ID | Name | Cadence |
|---|---|---|
| 0x350 | TSSI_HEARTBEAT | Nominal 5 Hz, 200 ms |
| 0x351 | TSSI_EVENT | Startup snapshot and captured EXTI events |

## Heartbeat (0x350)

| Byte | Field |
|---|---|
| 0 | Protocol version (1) |
| 1 | Normalized fault mask |
| 2 | Sticky diagnostic errors |
| 3 | Heartbeat counter (0 through 8, then wraps to 0) |
| 4–7 | MCU uptime, unsigned 32-bit milliseconds |

The counter advances only after the CAN controller accepts the frame into a mailbox. Acceptance is not proof of on-bus transmission or reception. A missed enqueue sets a sticky error and is retried at the next periodic opportunity (no burst catch-up). A receiver should treat missing heartbeats, stale counters, unexpected sequence gaps or invalid versions as diagnostic communication failures; a suggested timeout is 600 ms, subject to vehicle network validation.

## Event (0x351)

| Byte | Field |
|---|---|
| 0 | Protocol version (1) |
| 1 | Normalized fault snapshot captured in ISR |
| 2 | Low nibble: source mask; high nibble: sticky error mask at enqueue time |
| 3 | Capture sequence, wraps modulo 256 |
| 4–7 | ISR timestamp, unsigned 32-bit milliseconds |

Source bits: 0 = BMS, 1 = IMD, 2 = latch; startup snapshot has source mask zero. Sequence increments on every capture attempt including dropped events, allowing a receiver to detect gaps. Queue has 15 usable slots (16 storage slots with one reserved). On full queue, newest events are dropped and overflow is flagged. Heartbeat is prioritized by the foreground scheduler and one mailbox is reserved from event use. CAN hardware retransmissions can still delay transmission. Timestamp is ISR observation time with 1 ms resolution, not a hardware edge-capture timestamp. Very fast edges may coalesce in EXTI; simultaneous edges can share the same snapshot. No guarantee of lossless event logging. Uptime wraps roughly every 49.7 days and restarts after an MCU reset.

## Fault mask (both messages)

| Bit | Meaning when set |
|---|---|
| 0 | BMS fault active (conditioned input low) |
| 1 | IMD fault active (conditioned input low) |
| 2 | Hardware latch active (conditioned feedback high) |
| 3–7 | Reserved, zero |

## Error mask

| Bit | Meaning when set |
|---|---|
| 0 | Event queue overflow occurred |
| 1 | CAN initialization or controller error observed |
| 2 | Frame could not be enqueued when attempted |
| 3 | Independent watchdog reset detected at boot |
| 4–7 | Reserved, zero (heartbeat only) |

Flags persist for the current MCU boot. The watchdog-reset flag reflects the MCU reset cause, not a 12 V power cycle. CAN automatic bus-off recovery is enabled; recovery cannot guarantee eventual delivery. If initialization fails, no CAN frame is possible until a later successful initialization (this prototype does not retry initialization). The hardware safety indication must be independent of all of these outcomes.

Example heartbeat payload `01 05 00 08 78 56 34 12`: protocol 1, BMS fault plus hardware latch active, no firmware diagnostic errors, heartbeat counter 8, uptime 0x12345678 ms. Next accepted heartbeat uses counter 0.
