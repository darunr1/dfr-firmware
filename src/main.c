#include "stm32f4xx_hal.h"
#include "board_config.h"
#include "tssi.h"

static CAN_HandleTypeDef can;
static IWDG_HandleTypeDef watchdog;
static tssi_queue_t queue;
static tssi_state_t state;
static bool can_ready;

static uint8_t read_faults(void) {
    uint32_t levels = TSSI_INPUT_PORT->IDR;
    return (uint8_t)((!(levels & TSSI_BMS_PIN) ? TSSI_BMS : 0u) |
                     (!(levels & TSSI_IMD_PIN) ? TSSI_IMD : 0u) |
                     ((levels & TSSI_LATCH_PIN) ? TSSI_LATCH : 0u));
}
static uint32_t lock_irq(void) { uint32_t p = __get_PRIMASK(); __disable_irq(); return p; }
static void unlock_irq(uint32_t p) { __set_PRIMASK(p); }

void SysTick_Handler(void) { HAL_IncTick(); }
void EXTI0_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(TSSI_BMS_PIN); }
void EXTI1_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(TSSI_IMD_PIN); }
void EXTI2_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(TSSI_LATCH_PIN); }
void HAL_GPIO_EXTI_Callback(uint16_t pin) {
    uint8_t source = pin == TSSI_BMS_PIN ? TSSI_BMS :
                     pin == TSSI_IMD_PIN ? TSSI_IMD : TSSI_LATCH;
    tssi_capture(&queue, HAL_GetTick(), read_faults(), source);
}
static void gpio_init(void) {
    __HAL_RCC_GPIOA_CLK_ENABLE(); __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_SYSCFG_CLK_ENABLE();
    GPIO_InitTypeDef g = {0};
    g.Pin = TSSI_BMS_PIN | TSSI_IMD_PIN | TSSI_LATCH_PIN;
    g.Mode = GPIO_MODE_IT_RISING_FALLING;
    /* External conditioning must supply defined levels, including disconnected cases. */
    g.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(TSSI_INPUT_PORT, &g);
    g.Pin = TSSI_CAN_RX | TSSI_CAN_TX; g.Mode = GPIO_MODE_AF_PP;
    g.Pull = GPIO_NOPULL; g.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    g.Alternate = GPIO_AF9_CAN1;
    HAL_GPIO_Init(TSSI_CAN_PORT, &g);
}
static void enable_exti(void) {
    /* Same preemption priority prevents ISR queue producer nesting. */
    HAL_NVIC_SetPriority(EXTI0_IRQn, 5, 0);
    HAL_NVIC_SetPriority(EXTI1_IRQn, 5, 0);
    HAL_NVIC_SetPriority(EXTI2_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(EXTI0_IRQn); HAL_NVIC_EnableIRQ(EXTI1_IRQn);
    HAL_NVIC_EnableIRQ(EXTI2_IRQn);
}
static bool can_init(void) {
    __HAL_RCC_CAN1_CLK_ENABLE();
    can.Instance = CAN1;
    can.Init.Prescaler = TSSI_CAN_PRESCALER;
    can.Init.Mode = CAN_MODE_NORMAL;
    can.Init.SyncJumpWidth = CAN_SJW_1TQ;
    can.Init.TimeSeg1 = TSSI_CAN_BS1;
    can.Init.TimeSeg2 = TSSI_CAN_BS2;
    can.Init.TimeTriggeredMode = DISABLE;
    can.Init.AutoBusOff = ENABLE;
    can.Init.AutoWakeUp = DISABLE;
    can.Init.AutoRetransmission = ENABLE;
    can.Init.ReceiveFifoLocked = DISABLE;
    can.Init.TransmitFifoPriority = ENABLE;
    /* No receive filters enabled: diagnostics TX only, no remote reset or control. */
    return HAL_CAN_Init(&can) == HAL_OK && HAL_CAN_Start(&can) == HAL_OK;
}
static bool send_frame(const tssi_frame_t *f) {
    if (!can_ready || (CAN1->ESR & CAN_ESR_BOFF) || HAL_CAN_GetTxMailboxesFreeLevel(&can) == 0u)
        return false;
    CAN_TxHeaderTypeDef h = {0};
    h.StdId = f->id; h.IDE = CAN_ID_STD; h.RTR = CAN_RTR_DATA; h.DLC = 8;
    uint32_t mailbox;
    uint8_t data[8];
    for (unsigned i = 0; i < 8; ++i) data[i] = f->data[i];
    return HAL_CAN_AddTxMessage(&can, &h, data, &mailbox) == HAL_OK;
}
int main(void) {
    HAL_Init();
    /* Reference target deliberately uses reset HSI 16 MHz and APB1 /1. */
    bool wdt_reset = __HAL_RCC_GET_FLAG(RCC_FLAG_IWDGRST) != RESET;
    __HAL_RCC_CLEAR_RESET_FLAGS();
    watchdog.Instance = IWDG; watchdog.Init.Prescaler = IWDG_PRESCALER_64;
    watchdog.Init.Reload = TSSI_WDT_RELOAD;
    if (HAL_IWDG_Init(&watchdog) != HAL_OK) { for (;;) {} }
    tssi_queue_init(&queue);
    tssi_init(&state, HAL_GetTick(), wdt_reset);
    gpio_init();
    /* Boot snapshot uses source=0; does not clear or write hardware latch. */
    tssi_capture(&queue, HAL_GetTick(), read_faults(), 0);
    enable_exti();
    can_ready = can_init();
    if (!can_ready) state.errors |= TSSI_ERR_CAN;
    for (;;) {
        uint32_t now = HAL_GetTick();
        if (can_ready && ((CAN1->ESR & (CAN_ESR_EWGF | CAN_ESR_EPVF | CAN_ESR_BOFF)) ||
                          HAL_CAN_GetError(&can) != HAL_CAN_ERROR_NONE)) state.errors |= TSSI_ERR_CAN;
        uint32_t p = lock_irq();
        if (queue.overflow) state.errors |= TSSI_ERR_OVERFLOW;
        unlock_irq(p);
        tssi_frame_t frame;
        /* Heartbeat gets first opportunity every 200 ms, even under event bursts. */
        if (tssi_heartbeat_due(&state, now)) {
            tssi_heartbeat(&state, now, read_faults(), &frame);
            tssi_heartbeat_result(&state, send_frame(&frame));
        }
        tssi_event_t event;
        p = lock_irq(); bool has_event = tssi_peek(&queue, &event); unlock_irq(p);
        /* Keep queued event until accepted by bxCAN; reserve one mailbox for heartbeat. */
        if (has_event && can_ready && HAL_CAN_GetTxMailboxesFreeLevel(&can) > 1u) {
            tssi_event_frame(&event, state.errors, &frame);
            if (send_frame(&frame)) { p = lock_irq(); tssi_pop(&queue); unlock_irq(p); }
            else state.errors |= TSSI_ERR_TX;
        }
        /* CAN failures do not masquerade as a hung CPU. Feed only from foreground. */
        HAL_IWDG_Refresh(&watchdog);
    }
}
