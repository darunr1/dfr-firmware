#include "tssi_stm32.h"
#include "tssi.h"
/* Integration template: deliberately blocked until input interface and CAN
 * timing/IDs have been reviewed by the team. Define after bench approval. */
#ifndef TSSI_BENCH_CONFIG_APPROVED
#error "Confirm conditioned GPIO polarity, electrical levels, CAN timing and IDs before enabling target build"
#endif
#ifndef TSSI_FAULT_ACTIVE_LOW
#error "Define TSSI_FAULT_ACTIVE_LOW to 0 or 1 after checking both inputs"
#endif
#if TSSI_FAULT_ACTIVE_LOW != 0 && TSSI_FAULT_ACTIVE_LOW != 1
#error "Invalid TSSI_FAULT_ACTIVE_LOW"
#endif
static tssi state;
static FDCAN_HandleTypeDef *can_handle;
static IWDG_HandleTypeDef *wdg_handle;
static volatile bool started;
static uint32_t now(void *ctx){(void)ctx;return HAL_GetTick();}
static uint8_t read(void *ctx){(void)ctx;uint32_t gpio=GPIOA->IDR;
    bool b=(gpio & GPIO_PIN_0)!=0u, i=(gpio & GPIO_PIN_1)!=0u;
#if TSSI_FAULT_ACTIVE_LOW
    b=!b;i=!i;
#endif
    return (uint8_t)((b?TSSI_BMS:0u)|(i?TSSI_IMD:0u));
}
static uint32_t lock(void *ctx){(void)ctx;uint32_t p=__get_PRIMASK();__disable_irq();return p;}
static void unlock(void *ctx,uint32_t p){(void)ctx;__set_PRIMASK(p);}
static bool send(void *ctx,const tssi_frame *f){(void)ctx;
    FDCAN_TxHeaderTypeDef h={0};uint8_t payload[8];
    for(unsigned i=0;i<8;i++)payload[i]=f->data[i];
    h.Identifier=f->id;h.IdType=FDCAN_STANDARD_ID;h.TxFrameType=FDCAN_DATA_FRAME;
    h.DataLength=FDCAN_DLC_BYTES_8;h.ErrorStateIndicator=FDCAN_ESI_ACTIVE;
    h.BitRateSwitch=FDCAN_BRS_OFF;h.FDFormat=FDCAN_CLASSIC_CAN;
    h.TxEventFifoControl=FDCAN_NO_TX_EVENTS;h.MessageMarker=0;
    return HAL_FDCAN_AddMessageToTxFifoQ(can_handle,&h,payload)==HAL_OK;
}
static bool bus(void *ctx){(void)ctx;FDCAN_ProtocolStatusTypeDef p={0};
    return HAL_FDCAN_GetProtocolStatus(can_handle,&p)!=HAL_OK || p.BusOff || p.ErrorPassive || p.Warning;
}
static void feed(void *ctx){(void)ctx;(void)HAL_IWDG_Refresh(wdg_handle);}
HAL_StatusTypeDef tssi_stm32_start(FDCAN_HandleTypeDef *can,IWDG_HandleTypeDef *wdg){
    can_handle=can;wdg_handle=wdg;
    if(HAL_FDCAN_Start(can)!=HAL_OK)return HAL_ERROR;
    uint32_t p=lock(0);
    tssi_init(&state,(tssi_io){0,now,read,lock,unlock,send,feed,bus});started=true;
    unlock(0,p);return HAL_OK;
}
void tssi_stm32_step(void){if(started)tssi_step(&state);}
/* STM32G0 HAL has separate rising/falling callbacks. Merge with existing
 * application callbacks if already defined; do not duplicate symbols. */
static void capture(uint16_t pin){if(started && (pin & (GPIO_PIN_0|GPIO_PIN_1)))
    tssi_isr_capture(&state,HAL_GetTick(),read(0));}
void HAL_GPIO_EXTI_Rising_Callback(uint16_t pin){capture(pin);}
void HAL_GPIO_EXTI_Falling_Callback(uint16_t pin){capture(pin);}
