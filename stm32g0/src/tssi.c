#include "tssi.h"
#include <string.h>
static void put32(uint8_t *b, uint32_t n) {
    for (unsigned i=0; i<4; ++i) b[i]=(uint8_t)(n>>(8u*i));
}
static uint8_t mask(uint8_t x) { return x & (TSSI_BMS | TSSI_IMD); }
static void event(tssi *s, uint8_t next, uint32_t ms, uint8_t changed) {
    s->faults=mask(next); s->observed |= s->faults;
    s->event=(tssi_frame){.id=TSSI_EVENT_ID,.data={1,s->faults,changed,s->errors,0,0,0,0}};
    put32(&s->event.data[4],ms); s->pending=true;
}
void tssi_init(tssi *s, tssi_io io) {
    memset(s,0,sizeof(*s)); s->io=io;
    s->errors=TSSI_ERR_HW_LATCH_UNKNOWN;
    uint32_t now=io.now_ms(io.ctx);
    s->last_heartbeat=now-TSSI_HEARTBEAT_MS;
    event(s,io.read_faults(io.ctx),now,0); /* boot snapshot */
}
void tssi_isr_capture(tssi *s, uint32_t ms, uint8_t faults) {
    uint8_t h=s->head, next=(uint8_t)((h+1u)%TSSI_EVENT_CAPACITY);
    if(next==s->tail){s->overflow=true;return;}
    s->queue[h].ms=ms; s->queue[h].faults=mask(faults); s->head=next;
}
static bool pop(tssi *s,tssi_sample *sample) {
    uint32_t key=s->io.lock(s->io.ctx);
    bool available=s->tail!=s->head;
    if(available){uint8_t t=s->tail; sample->ms=s->queue[t].ms; sample->faults=s->queue[t].faults;
        s->tail=(uint8_t)((t+1u)%TSSI_EVENT_CAPACITY);}
    if(s->overflow){s->errors |= TSSI_ERR_OVERFLOW | TSSI_ERR_RESYNC; s->overflow=false;}
    s->io.unlock(s->io.ctx,key); return available;
}
static void try_event(tssi *s) {
    if(s->pending){if(s->io.send(s->io.ctx,&s->event))s->pending=false; else s->errors |= TSSI_ERR_TX;}
}
void tssi_step(tssi *s) {
    uint32_t now=s->io.now_ms(s->io.ctx);
    if(s->io.bus_error && s->io.bus_error(s->io.ctx))s->errors |= TSSI_ERR_BUS;
    /* Bounded foreground work; retain events on TX backpressure. */
    try_event(s);
    for(unsigned i=0; i<TSSI_EVENT_CAPACITY && !s->pending; ++i){
        tssi_sample sample;
        if(!pop(s,&sample))break;
        uint8_t changed=s->faults ^ sample.faults;
        if(changed){event(s,sample.faults,sample.ms,changed);try_event(s);}
    }
    /* Reconcile with a fresh snapshot only after draining captured edges.
       Lock prevents foreground polling from racing a new interrupt. */
    uint32_t key=s->io.lock(s->io.ctx);
    if(s->overflow){s->errors |= TSSI_ERR_OVERFLOW | TSSI_ERR_RESYNC;s->overflow=false;}
    if(!s->pending && s->head==s->tail){
        uint8_t fresh=mask(s->io.read_faults(s->io.ctx));
        if(fresh!=s->faults){s->errors |= TSSI_ERR_RESYNC;event(s,fresh,s->io.now_ms(s->io.ctx),fresh^s->faults);}
    }
    /* Heartbeat reports current sampled inputs even when event queue is backed up.
       observed is a diagnostic history since MCU boot, not physical latch state. */
    uint8_t live=mask(s->io.read_faults(s->io.ctx));
    s->io.unlock(s->io.ctx,key);
    try_event(s);
    if((uint32_t)(now-s->last_heartbeat)>=TSSI_HEARTBEAT_MS){
        tssi_frame f={.id=TSSI_HEARTBEAT_ID,.data={1,live,(uint8_t)(s->observed|live),s->errors,s->counter,0,0,0}};
        s->observed |= live;
        if(s->io.send(s->io.ctx,&f))s->counter=(uint8_t)((s->counter+1u)%9u);
        else s->errors |= TSSI_ERR_TX;
        s->last_heartbeat=now;
    }
    /* A live loop is not a healthy CAN bus. Bus outages are diagnostic errors,
       not a reason to reset repeatedly. No watchdog refresh in interrupts. */
    s->io.watchdog_service(s->io.ctx);
}
