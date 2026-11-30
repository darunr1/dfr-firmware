# TSSI Firmware

Diagnostic firmware for the display and communication board (PCB 2) of a two-board Tractive System Status Indicator. Written in embedded C with STM32 HAL and a host-testable protocol core.

**Engineering prototype — not a safety controller, not FSAE compliance evidence, and not validated on vehicle hardware.** The independent PCB 1 hardware logic and latch must drive the red and green indicators without firmware. This repository intentionally does not implement LED control, a shutdown command, or a hardware-latch reset.

## Features

- Active-low BMS and IMD monitoring, plus read-only active-high hardware latch feedback.
- Both-edge EXTI interrupts capture a millisecond timestamp, input snapshot, and interrupt source into a bounded queue; CAN operations run in foreground.
- Classical CAN 2.0A, standard 11-bit identifiers; event frames and nominal 5 Hz heartbeat with a modulo-9 counter (0–8).
- Sticky diagnostic error flags for queue overflow, CAN faults, failed transmission enqueue and watchdog reset.
- Independent watchdog with nominal two-second timeout; no watchdog refresh in interrupt handlers.
- Host C tests and GitHub Actions checks for host logic and STM32 build.

## Layout

```
include/board_config.h   Provisional STM32 pin and timing mapping
include/tssi.h           Protocol and event queue types
src/main.c               GPIO, EXTI, CAN, watchdog and foreground loop
src/tssi.c               Portable protocol encoder and queue
tests/test_tssi.c        Host-side assertions
docs/can-protocol.md     Wire format and receiver expectations
docs/bench-validation.md Hardware integration and validation checklist
platformio.ini          STM32Cube reference environment
```

## Build and test

Host logic (Linux, macOS or WSL with C compiler and make):

```sh
make test
```

Reference MCU build (requires PlatformIO):

```sh
pio run -e nucleo_f446re
```

The source PDF does not specify a microcontroller or pinout. The STM32F446RE/Nucleo target is an assumption, not a description of the actual PCB. The firmware uses STM32 HAL and assumes the reset HSI clock at 16 MHz, APB1 /1, and CAN bitrate of 500 kbit/s. Verify clock accuracy and timing against the real CAN network; use a suitable crystal-derived clock if required. Change the MCU target, pin/EXTI mapping, clocks, bitrate, transceiver controls and watchdog setup to match the final schematic. The reference firmware assumes an externally enabled transceiver and a conditioned 3.3 V latch tap. Do not connect raw 12 V signals to MCU pins.

Once the hardware and build are reviewed, use a low-voltage isolated bench setup and the appropriate ST-Link programmer. Do not flash directly onto a live vehicle or connect high-voltage equipment for initial testing.

## Status

Host tests compiled with C11 and warnings as errors and passed locally. The ARM toolchain and board hardware were unavailable during creation; the target build, CAN timing, reset behavior, interrupts, and HIL tests are pending. GitHub Actions is configured; consult the Actions tab for current results. No safety certification or guaranteed event-delivery claim is made.

## Design boundary

A high BMS/IMD input represents healthy; low represents fault. The hardware latch is independent of the MCU reset and remains active until the actual 12 V supply is cycled, as specified by the project brief. MCU status is observational only; even a dead or disconnected MCU must not defeat the physical indication. Coordinate the latch feedback and the GPIO protection with the PCB designers. See the [protocol](docs/can-protocol.md) and [bench validation plan](docs/bench-validation.md).
