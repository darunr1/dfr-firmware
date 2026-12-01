#include "tssi.h"
#include <assert.h>
#include <stdio.h>
typedef struct {uint32_t ms, feeds;uint8_t faults;bool blocked,bus; tssi_frame frames[128];unsigned n;} fake;
static uint32_t now(void *p){return ((fake*)p)->ms;}
static uint8_t read(void *p){return ((fake*)p)->faults;}
static uint32_t lock(void *p){(void)p;return 0;}
static void unlock(void *p,uint32_t k){(void)p;(void)k;}
static bool send(void *p,const tssi_frame *f){fake *x=p;if(x->blocked)return false;assert(x->n<128);x->frames[x->n++]=*f;return true;}
static void feed(void *p){++((fake*)p)->feeds;}
static bool bus(void *p){return ((fake*)p)->bus;}
static void init(tssi *s,fake *f){tssi_init(s,(tssi_io){f,now,read,lock,unlock,send,feed,bus});}
static void edge(tssi *s,fake *f,uint8_t v,uint32_t ms){f->ms=ms;f->faults=v;tssi_isr_capture(s,ms,v);}
static void boot(void){fake f={.faults=TSSI_IMD};tssi s;init(&s,&f);tssi_step(&s);assert(f.n==2 && f.frames[0].id==TSSI_EVENT_ID && f.frames[0].data[1]==TSSI_IMD);assert(f.frames[1].data[4]==0 && f.feeds==1);}
static void edges(void){fake f={0};tssi s;init(&s,&f);tssi_step(&s);edge(&s,&f,TSSI_BMS,0x1234);edge(&s,&f,3,0x1235);edge(&s,&f,0,0x1236);tssi_step(&s);assert(f.frames[2].data[1]==1 && f.frames[2].data[2]==1 && f.frames[2].data[4]==0x34 && f.frames[2].data[5]==0x12);assert(f.frames[3].data[1]==3 && f.frames[4].data[1]==0);assert(s.observed==3 && s.faults==0);}
static void heartbeat(void){fake f={0};tssi s;init(&s,&f);tssi_step(&s);for(unsigned i=1;i<=10;i++){f.ms=i*200-1;tssi_step(&s);assert(f.n==i+1);f.ms++;tssi_step(&s);assert(f.frames[f.n-1].data[4]==i%9);}}
static void backpressure(void){fake f={0};tssi s;init(&s,&f);f.blocked=true;tssi_step(&s);assert(s.pending && s.counter==0 && s.errors&TSSI_ERR_TX);edge(&s,&f,1,10);f.blocked=false;f.ms=200;tssi_step(&s);assert(!s.pending && f.n==3 && s.counter==1);}
static void overflow(void){fake f={0};tssi s;init(&s,&f);tssi_step(&s);for(unsigned i=0;i<24;i++)edge(&s,&f,(uint8_t)(i%2+1),i+1);f.faults=0;tssi_step(&s);assert(s.errors&TSSI_ERR_OVERFLOW);assert(s.faults==0);}
static void resync(void){fake f={0};tssi s;init(&s,&f);tssi_step(&s);f.faults=2;f.bus=true;tssi_step(&s);assert(s.faults==2 && s.errors&TSSI_ERR_RESYNC && s.errors&TSSI_ERR_BUS);}
static void wrap(void){fake f={.ms=UINT32_MAX-100};tssi s;init(&s,&f);tssi_step(&s);f.ms=99;tssi_step(&s);assert(f.n==3 && f.frames[2].data[4]==1);}
int main(void){boot();edges();heartbeat();backpressure();overflow();resync();wrap();puts("7 test scenarios passed");return 0;}
