#ifndef TSSI_H
#define TSSI_H
#include <stdbool.h>
#include <stdint.h>

/* All status bits are normalized; a set bit means a fault. */
enum { TSSI_BMS = 1u, TSSI_IMD = 2u, TSSI_LATCH = 4u, TSSI_FAULT_MASK = 7u };
enum { TSSI_ERR_OVERFLOW = 1u, TSSI_ERR_CAN = 2u, TSSI_ERR_TX = 4u,
       TSSI_ERR_WATCHDOG_RESET = 8u };
enum { TSSI_HEARTBEAT_ID = 0x350u, TSSI_EVENT_ID = 0x351u, TSSI_VERSION = 1u,
       TSSI_QUEUE_CAPACITY = 16u, TSSI_HEARTBEAT_MS = 200u };
typedef struct { uint16_t id; uint8_t data[8]; } tssi_frame_t;
typedef struct { uint32_t timestamp; uint8_t faults, source, sequence; } tssi_event_t;
typedef struct {
    /* Access from ISR or foreground with interrupts masked. */
    volatile tssi_event_t events[TSSI_QUEUE_CAPACITY];
    volatile uint8_t read, write, overflow, sequence;
} tssi_queue_t;
typedef struct { uint32_t last_attempt; uint8_t counter; uint8_t errors; } tssi_state_t;

void tssi_queue_init(tssi_queue_t *q);
void tssi_capture(tssi_queue_t *q, uint32_t timestamp, uint8_t faults, uint8_t source);
bool tssi_peek(const tssi_queue_t *q, tssi_event_t *event);
void tssi_pop(tssi_queue_t *q);
void tssi_init(tssi_state_t *s, uint32_t now, bool watchdog_reset);
bool tssi_heartbeat_due(const tssi_state_t *s, uint32_t now);
void tssi_heartbeat(tssi_state_t *s, uint32_t now, uint8_t faults, tssi_frame_t *out);
void tssi_heartbeat_result(tssi_state_t *s, bool accepted);
void tssi_event_frame(const tssi_event_t *event, uint8_t errors, tssi_frame_t *out);
#endif
