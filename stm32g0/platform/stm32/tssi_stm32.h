#ifndef TSSI_STM32_H
#define TSSI_STM32_H
#include "stm32g0xx_hal.h"
/* Called once after CubeMX GPIO/FDCAN/IWDG initialization. */
HAL_StatusTypeDef tssi_stm32_start(FDCAN_HandleTypeDef *can,IWDG_HandleTypeDef *wdg);
void tssi_stm32_step(void);
#endif
