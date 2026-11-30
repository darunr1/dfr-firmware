#include "tssi.h"
#include <assert.h>
#include <stdio.h>
static void test_heartbeat(void) {
    tssi_state_t s; tssi_frame_t f;
    tssi_init(&s, 100u, false);
    assert(tssi_heartbeat_due(&s, 100u));
    for (unsigned i=0; i<18; ++i) {
        uint32_t now=100u+i*200u;
        assert(tssi_heartbeat_due(&s, now));
        tssi_heartbeat(&s, now, TSSI_LATCH|TSSI_IMD, &f);
        assert(f.id==0x350 && f.data[0]==1 && f.data[1]==6 && f.data[2]==0 && f.data[3]==i%9);
        assert(!tssi_heartbeat_due(&s, now+199u));
        tssi_heartbeat_result(&s, true);
    }
    assert(s.counter==0);
}
static void test_failed_tx_and_watchdog(void) {
    tssi_state_t s; tssi_frame_t f;
    tssi_init(&s,0,true);
    tssi_heartbeat(&s,0,0,&f); assert(f.data[2]==TSSI_ERR_WATCHDOG_RESET);
    tssi_heartbeat_result(&s,false); assert(s.counter==0);
    tssi_heartbeat(&s,200,0,&f); assert(f.data[2]==(TSSI_ERR_WATCHDOG_RESET|TSSI_ERR_TX));
    tssi_heartbeat_result(&s,true); assert(s.counter==1);
}
static void test_wrap(void) {
    tssi_state_t s; tssi_frame_t f;
    tssi_init(&s,UINT32_MAX-100u,false);
    tssi_heartbeat(&s,UINT32_MAX-100u,0,&f);
    assert(!tssi_heartbeat_due(&s,98)); assert(tssi_heartbeat_due(&s,99));
}
static void test_events(void) {
    tssi_queue_t q; tssi_event_t e; tssi_frame_t f;
    tssi_queue_init(&q); assert(!tssi_peek(&q,&e));
    tssi_capture(&q,0x12345678u,TSSI_BMS|TSSI_LATCH,TSSI_BMS);
    tssi_capture(&q,0x12345679u,TSSI_LATCH,TSSI_BMS);
    assert(tssi_peek(&q,&e)); tssi_event_frame(&e,TSSI_ERR_CAN,&f);
    assert(f.id==0x351 && f.data[0]==1 && f.data[1]==5 && f.data[2]==0x21 && f.data[3]==0);
    assert(f.data[4]==0x78 && f.data[5]==0x56 && f.data[6]==0x34 && f.data[7]==0x12);
    assert(tssi_peek(&q,&e) && e.sequence==0); tssi_pop(&q);
    assert(tssi_peek(&q,&e) && e.faults==TSSI_LATCH && e.sequence==1);
    tssi_pop(&q); assert(!tssi_peek(&q,&e));
}
static void test_overflow(void) {
    tssi_queue_t q; tssi_event_t e;
    tssi_queue_init(&q);
    for (unsigned i=0;i<TSSI_QUEUE_CAPACITY;++i) tssi_capture(&q,i,0,1);
    assert(q.overflow==1);
    for (unsigned i=0;i<TSSI_QUEUE_CAPACITY-1;++i) {
        assert(tssi_peek(&q,&e) && e.sequence==i); tssi_pop(&q);
    }
    assert(!tssi_peek(&q,&e));
    tssi_capture(&q,99,1,1); assert(tssi_peek(&q,&e) && e.sequence==TSSI_QUEUE_CAPACITY);
}
int main(void) {
    test_heartbeat(); test_failed_tx_and_watchdog(); test_wrap(); test_events(); test_overflow();
    puts("PASS: 5 test groups (heartbeat, TX/reset, rollover, events, overflow)");
    return 0;
}
