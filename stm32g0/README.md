# TSSI diagnostic firmware starter

First implementation of the portable firmware core and an STM32G0 HAL adapter template. Not production-ready or flash-ready. The physical safety indicator and latch remain entirely hardwired and independent of this firmware.

This directory is the proposed STM32G0 replacement for the earlier STM32F446 reference prototype in the repository root. The two protocols and target configurations differ; do not combine them or use the older target for PCB 2.

## Run host tests

Requires CMake >=3.16 and a C11 compiler (GCC/Clang recommended). From this folder:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

The host suite tests boot snapshot, fault edge events, timestamp encoding, heartbeat cadence/counter rollover, backpressure, queue overflow, resync/bus error, and tick wrap. CI workflow runs these tests. Host tests do not exercise MCU peripherals or electrical behavior.

## Integrate in STM32CubeIDE (after hardware review)

1. Create an STM32 project for STM32G0B1CBTx (select the exact fitted part). Enable Serial Wire debugging and configure PA0/PA1 as both-edge EXTI, no pull until confirmed with board designer; enable EXTI0_1 IRQ. Use one IRQ priority for capture callbacks. Configure PB12/PB13 as FDCAN2 RX/TX AF3. Keep physical indicators under hardware control only.
2. Configure FDCAN2 in Classical CAN normal mode with nominal timing calculated from actual kernel clock and team-approved bitrate, TX FIFO, and auto retransmission policy reviewed by team. Initial testing should use internal loopback or isolated bench bus with appropriate termination/ACK node. Configure IWDG with a reviewed timeout (e.g. ~1 s nominal for bench, verify LSI tolerance). SysTick provides 1 ms tick. Verify generated code initializes GPIO, FDCAN2 and IWDG and handles EXTI0_1 IRQ for both pins.
3. Copy `include/tssi.h` into `Core/Inc`, `src/tssi.c` into `Core/Src`, `platform/stm32/tssi_stm32.h` into `Core/Inc`, and `platform/stm32/tssi_stm32.c` into `Core/Src`. Confirm HAL version compatibility. The adapter is intentionally compile-gated pending approval; once electrical polarity and CAN settings are verified, define `TSSI_BENCH_CONFIG_APPROVED` and `TSSI_FAULT_ACTIVE_LOW=1` (or 0 if both inputs active-high) in project compiler symbols. If input polarities differ, update the adapter first. Use CubeMX generated IRQ handlers.
4. In main.c USER CODE Includes add `#include "tssi_stm32.h"`. In USER CODE 2 after generated initialization add `if (tssi_stm32_start(&hfdcan2, &hiwdg) != HAL_OK) { Error_Handler(); }`. In USER CODE WHILE/3 call `tssi_stm32_step();` every loop, with no long blocking calls. Merge EXTI callbacks if your project already has them.
5. Build and review warnings; no target binary is included. Test on a supervised isolated low-voltage bench only after electrical review. Verify a MCU hang leads to watchdog reset without affecting the physical indicator or latch. Do not connect to a live tractive system.

## Pending

- Obtain PCB 1 schematic and confirm MCU input levels/polarity, latch feedback, connector.
- Agree on CAN IDs, nominal bitrate, bus error handling, and timeout requirements with network owner.
- Generate CubeMX project and build target adapter against installed STM32 HAL; not verified in this host-only environment.
- Bench-test with hardware owners, including boot with fault active, BMS/IMD activation/recovery, simultaneous events, bus disconnect, and watchdog reset. Hardware latch must remain set until physical power cycle even if MCU resets.
- Keep team-specific hardware material private unless approved for publication.

See `docs/hardware-interface.md` and `docs/can-protocol.md`.
