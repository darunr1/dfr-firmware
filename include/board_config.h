#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H
/* PROVISIONAL bench mapping. Confirm against PCB 2 schematic before flashing. */
#define TSSI_INPUT_PORT GPIOA
#define TSSI_BMS_PIN GPIO_PIN_0
#define TSSI_IMD_PIN GPIO_PIN_1
#define TSSI_LATCH_PIN GPIO_PIN_2
#define TSSI_CAN_PORT GPIOB
#define TSSI_CAN_RX GPIO_PIN_8
#define TSSI_CAN_TX GPIO_PIN_9
/* STM32F446 reset clock: HSI 16 MHz, APB1 undivided. 500 kbit/s nominal. */
#define TSSI_CAN_PRESCALER 2u
#define TSSI_CAN_BS1 CAN_BS1_13TQ
#define TSSI_CAN_BS2 CAN_BS2_2TQ
/* LSI nominal 32 kHz: 64 * (999+1) / 32000 ~= 2 seconds. */
#define TSSI_WDT_RELOAD 999u
#endif
