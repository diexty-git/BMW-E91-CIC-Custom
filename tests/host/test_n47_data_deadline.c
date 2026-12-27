#include <assert.h>
#include <stdio.h>
#include "../../examples/n47-sport/sport_data_job.h"

typedef struct { int late_open, opens, samples, closes; } Mock;
static void wait_until(cicfw_u32 deadline)
{
    cicfw_u32 now;
    do {
        usleep(1000);
        assert(!n47_data_clock(&now));
    } while((cicfw_u32)(now-deadline)>=0x80000000u);
}
static int open_source(void *ctx,int (*cancel)(void *),void *job,cicfw_u32 deadline)
{
    Mock *m=ctx;(void)cancel;(void)job;
    ++m->opens;
    if(m->late_open)wait_until(deadline+10u);
    return 0;
}
static int sample_source(void *ctx,int (*cancel)(void *),void *job,cicfw_u32 deadline,CicFwN47Values *v)
{
    Mock *m=ctx;cicfw_u32 now;(void)cancel;(void)job;
    ++m->samples;
    wait_until(deadline+10u);
    assert(!n47_data_clock(&now));
    v->signal[N47_RPM].valid=1;
    v->signal[N47_RPM].value=3000;
    v->signal[N47_RPM].updated=now;
    return 1;
}
static void close_source(void *ctx)
{
    ++((Mock *)ctx)->closes;
}
int main(void)
{
    const N47DataOps ops={open_source,sample_source,close_source};
    N47Telemetry mailbox;
    N47DataJob worker;
    unsigned mode;
    assert(!n47_telemetry_init(&mailbox));
    for(mode=0;mode<2;mode++){
        Mock m={0,0,0,0};
        unsigned spins;
        int result=1;
        m.late_open=(int)mode;
        assert(!n47_data_start(&worker,&mailbox,&ops,&m));
        for(spins=0;spins<6000 && result==1;spins++){
            CicFwN47Display d;
            cicfw_u32 now;
            assert(!n47_data_clock(&now));
            assert(!n47_telemetry_read(&mailbox,now,1500u,&d));
            assert(d.status[N47_RPM]==N47_MISSING);
            result=n47_data_finish(&worker);
            if(result==1)usleep(1000);
        }
        assert(result==0);
        assert(m.opens==1 && m.closes==1 && m.samples==(mode?0:1));
        assert(worker.result==-1);
    }
    n47_telemetry_destroy(&mailbox);
    puts("N47 late source callbacks rejected");
    return 0;
}
