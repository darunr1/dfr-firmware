#ifndef TSSI_H
#define TSSI_H
#include <stdbool.h>
#include <stdint.h>
#define TSSI_HEARTBEAT_MS 200u
#define TSSI_EVENT_CAPACITY 16u
#define TSSI_HEARTBEAT_ID 0x520u
#define TSSI_EVENT_ID 0x521u
#define TSSI_BMS 1u
#define TSSI_IMD 2u
#define TSSI_ERR_TX 1u
#define TSSI_ERR_OVERFLOW 2u
#define TSSI_ERR_RESYNC 4u
#define TSSI_ERR_BUS 8u
#define TSSI_ERR_HW_LATCH_UNKNOWN 16u
/* All public functions except tssi_isr_capture run in foreground. */
typedef struct { uint16_t id; uint8_t data[8]; } tssi_frame;
typedef struct { uint32_t ms; uint8_t faults; } tssi_sample;
typedef struct {
    void *ctx;
    uint32_t (*now_ms)(void *);
    uint8_t (*read_faults)(void *); /* normalized fault bits, NOT raw GPIO */
    uint32_t (*lock)(void *); /* save and disable interrupts */
    void (*unlock)(void *, uint32_t);
    bool (*send)(void *, const tssi_frame *); /* nonblocking enqueue */
    void (*watchdog_service)(void *);
    bool (*bus_error)(void *);
} tssi_io;
typedef struct {
    tssi_io io;
    volatile tssi_sample queue[TSSI_EVENT_CAPACITY];
    volatile uint8_t head, tail;
    volatile bool overflow;
    uint8_t faults, observed, errors, counter;
    uint32_t last_heartbeat;
    bool pending;
    tssi_frame event;
} tssi;
void tssi_init(tssi *s, tssi_io io);
void tssi_isr_capture(tssi *s, uint32_t ms, uint8_t faults);
void tssi_step(tssi *s);
#endif
