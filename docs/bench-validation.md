# Bench validation plan

The following are proposed engineering tests, not completed tests. Use a low-voltage isolated bench supply, conditioned signal emulator, independent indicator logic and CAN analyzer. No tractive voltage is needed. Have the PCB designer and team safety lead review before integrating with a vehicle.

## Provisional interface

| Signal | Reference pin | Assumed logic |
|---|---|---|
| BMS conditioned tap | PA0 / EXTI0 | Low = fault |
| IMD conditioned tap | PA1 / EXTI1 | Low = fault |
| Hardware latch tap | PA2 / EXTI2 | High = latched fault |
| CAN1 RX | PB8 / AF9 | To transceiver RXD |
| CAN1 TX | PB9 / AF9 | To transceiver TXD |

Validate actual voltage levels, input thresholds, defined behavior on open circuit and reset, input protection, interrupt routing, transceiver enable, common ground, termination and supply sequencing. Mapping assumes all three inputs share GPIOA. Changes to pin numbering require updating EXTI handlers, NVIC configuration and GPIO clocks, not merely the header defines. Pin definitions are not a PCB schematic. Confirm that MCU loading, power loss and reset cannot alter independent LED logic.

## Test matrix

| Test | Expected observation |
|---|---|
| Healthy power-up | PCB hardware drives green on/red off; startup snapshot and heartbeat show zero fault bits |
| BMS low / IMD high | Hardware drives red, BMS bit asserted; event records change |
| IMD low / BMS high | Hardware drives red, IMD bit asserted; event records change |
| Both low | Both raw fault bits asserted; hardware latch remains active |
| Both recover without supply cycle | Raw bits clear; latch bit stays high; hardware red remains on |
| Reset MCU only while hardware latched | Latch and red stay active; first MCU snapshot reflects latch |
| Remove power from MCU only | Independent indicators remain controlled by PCB hardware |
| Actual 12 V power cycle, both healthy | Hardware latch clears and normal indication resumes |
| Actual 12 V power cycle, fault still active | Hardware returns to fault indication |
| Healthy CAN bus | Standard IDs, DLC 8, 5 Hz nominal, counter cycles 0–8 |
| No ACK / bus-off / recovery | Firmware remains responsive, diagnostic flags after communication returns where possible; hardware unaffected |
| Burst input events | FIFO order for captured events; overflow error and sequence gaps on dropped captures |
| Force CPU foreground hang in controlled debugger bench test | Independent watchdog resets MCU; reset-cause error appears, hardware latch unaffected |
| Timestamp rollover | Modulo-32-bit uptime behavior remains correct |

Record measured GPIO-to-indicator latency, GPIO-to-event latency under load, heartbeat timing, CAN bitrate and bus recovery, actual watchdog timeout bounds, and fault latch behavior when MCU is unpowered. The software tests only verify protocol and queue logic. The independent hardware path, actual electrical behavior, competition rules and compliance must be verified separately.
