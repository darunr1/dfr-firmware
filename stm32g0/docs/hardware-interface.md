# Hardware interface — draft, bench only

Inspected the supplied root and three PCB 2 KiCad schematic sheets. MCU is STM32G0B1CBTx; CAN transceiver TCAN1042HGVDRQ1. The schematic uses global TXD/RXD nets. The following connections were traced to symbol pins; this is not electrical validation.

| Signal | MCU GPIO | LQFP48 pin | Status |
|---|---|---:|---|
| BMS tap | PA0 | 11 | Placeholder local net; verify connection and polarity with PCB 1 |
| IMD tap | PA1 | 12 | Placeholder local net; verify connection and polarity with PCB 1 |
| CAN RXD | PB12 | 24 | FDCAN2_RX AF3 |
| CAN TXD | PB13 | 25 | FDCAN2_TX AF3 |
| SWDIO | PA13 | 35 | Debug header wiring shown |
| SWCLK | PA14 | 36 | Debug header wiring shown |
| NRST | PF2 | 10 | Reset net shown |

ST datasheet: https://www.st.com/resource/en/datasheet/stm32g0b1cb.pdf

Before enabling target build, confirm PCB 1 output voltage levels, polarity at MCU after conditioning (both assumed same by adapter), inter-board connector, input bias and filtering, hardware latch status tap if any, transceiver supply and standby wiring, bus termination, shared network bitrate and CAN IDs. Review ERC/PCB and power/reset wiring with hardware owners. Never connect raw 12 V fault signals to MCU GPIO. Do not flash onto an energized vehicle or use this code to control safety LEDs. This is diagnostic-only; MCU reset must not clear the independent physical latch.
