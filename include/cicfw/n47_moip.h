#ifndef CICFW_N47_MOIP_H
#define CICFW_N47_MOIP_H
#include "cicfw/n47_worker.h"
#include <string.h>

/* Dedicated worker only. Caller must ensure exclusive diagnostic access.
 * Cancellation callback must be thread-safe if shared with UI. No auto route
 * discovery, no runtime registration. Blocking calls observe MOIP deadlines;
 * cancellation is cooperative between calls. */
typedef struct {
    CicFwMoip moip;
    int (*cancel)(void *);
    void *user;
    unsigned sent;
} CicFwN47Moip;

static int n47_moip_open(void *p,cicfw_u32 deadline)
{
    CicFwN47Moip *c=(CicFwN47Moip *)p;
    c->sent=0;
    return cicfw_moip_open_as(&c->moip,CICFW_MOIP_PORT,0xf7u,deadline);
}
static int n47_moip_send(void *p,unsigned target,unsigned tester,
                         const unsigned char *r,unsigned n,cicfw_u32 deadline)
{
    CicFwN47Moip *c=(CicFwN47Moip *)p;
    if(c->sent || !cicfw_n47_identity_allowed(tester,target,r,n)) return -1;
    c->sent=1;
    return cicfw_moip_send(&c->moip,target,tester,r,n,deadline);
}
static int n47_moip_receive(void *p,CicFwDiagFrame *f,cicfw_u32 deadline)
{
    return cicfw_moip_receive(&((CicFwN47Moip *)p)->moip,f,deadline);
}
static void n47_moip_close(void *p)
{
    cicfw_moip_close(&((CicFwN47Moip *)p)->moip);
}
static cicfw_u32 n47_moip_clock(void *p)
{
    (void)p;
    return cicfw_clock_ms();
}
static int n47_moip_cancel(void *p)
{
    CicFwN47Moip *c=(CicFwN47Moip *)p;
    return c->cancel ? c->cancel(c->user) : 0;
}
static unsigned cicfw_n47_moip_identify(int (*cancel)(void *),void *user,CicFwDiagFrame *identity)
{
    CicFwN47Moip c;
    static const CicFwN47Transport t={n47_moip_open,n47_moip_send,
        n47_moip_receive,n47_moip_close,n47_moip_clock,n47_moip_cancel};
    memset(&c,0,sizeof c);
    c.moip.sock=-1;
    c.cancel=cancel;
    c.user=user;
    return cicfw_n47_run_identity(&t,&c,identity);
}
#endif
