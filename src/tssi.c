#include "tssi.h"
#include <string.h>

static void put_u32(uint8_t *p, uint32_t v) {
    for (unsigned i = 0; i < 4; ++i) p[i] = (uint8_t)(v >> (8u*i));
}
void tssi_queue_init(tssi_queue_t *q) {
    q->read = q->write = q->overflow = q->sequence = 0;
}
/* Single producer (non-nesting EXTI IRQs), single consumer. No I/O or CAN. */
void tssi_capture(tssi_queue_t *q, uint32_t timestamp, uint8_t faults, uint8_t source) {
    uint8_t seq = q->sequence++;
    uint8_t next = (uint8_t)((q->write + 1u) % TSSI_QUEUE_CAPACITY);
    if (next == q->read) { q->overflow = 1; return; }
    q->events[q->write] = (tssi_event_t){timestamp, faults & TSSI_FAULT_MASK,
                                       source & TSSI_FAULT_MASK, seq};
    q->write = next;
}
bool tssi_peek(const tssi_queue_t *q, tssi_event_t *event) {
    if (q->read == q->write) return false;
    *event = q->events[q->read];
    return true;
}
void tssi_pop(tssi_queue_t *q) {
    if (q->read != q->write) q->read = (uint8_t)((q->read + 1u) % TSSI_QUEUE_CAPACITY);
}
void tssi_init(tssi_state_t *s, uint32_t now, bool watchdog_reset) {
    *s = (tssi_state_t){ .last_attempt = now - TSSI_HEARTBEAT_MS,
        .counter = 0, .errors = watchdog_reset ? TSSI_ERR_WATCHDOG_RESET : 0 };
}
bool tssi_heartbeat_due(const tssi_state_t *s, uint32_t now) {
    return (uint32_t)(now - s->last_attempt) >= TSSI_HEARTBEAT_MS;
}
void tssi_heartbeat(tssi_state_t *s, uint32_t now, uint8_t faults, tssi_frame_t *out) {
    s->last_attempt = now;
    *out = (tssi_frame_t){ .id = TSSI_HEARTBEAT_ID,
        .data = {TSSI_VERSION, faults & TSSI_FAULT_MASK, s->errors, s->counter, 0,0,0,0} };
    put_u32(&out->data[4], now);
}
void tssi_heartbeat_result(tssi_state_t *s, bool accepted) {
    if (accepted) s->counter = (uint8_t)((s->counter + 1u) % 9u);
    else s->errors |= TSSI_ERR_TX;
}
void tssi_event_frame(const tssi_event_t *e, uint8_t errors, tssi_frame_t *out) {
    *out = (tssi_frame_t){ .id = TSSI_EVENT_ID,
        .data = {TSSI_VERSION, e->faults, e->source, e->sequence, 0,0,0,0} };
    /* Event error flags in upper nibble of byte 2; lower nibble is source. */
    out->data[2] |= (uint8_t)((errors & 0x0fu) << 4);
    put_u32(&out->data[4], e->timestamp);
}
