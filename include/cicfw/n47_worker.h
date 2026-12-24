#ifndef CICFW_N47_WORKER_H
#define CICFW_N47_WORKER_H
#include "cicfw/n47_policy.h"
#include "cicfw/n47_session.h"
#include <string.h>

/* Experimental worker contract. All callbacks must respect the absolute
 * deadline; receive returns 1 frame, 0 timeout, -1 error. Open transfers
 * ownership only on success. Never run on the HMI thread. */
typedef struct {
    int (*open)(void *, cicfw_u32);
    int (*send)(void *, unsigned, unsigned, const unsigned char *, unsigned, cicfw_u32);
    int (*receive)(void *, CicFwDiagFrame *, cicfw_u32);
    void (*close)(void *);
    cicfw_u32 (*clock)(void *);
    int (*cancelled)(void *);
} CicFwN47Transport;

static unsigned cicfw_n47_run_identity(const CicFwN47Transport *t, void *ctx, CicFwDiagFrame *identity)
{
    static const unsigned char req[2]={0x1a,0x80};
    CicFwN47Session s={N47_IDLE,0};
    CicFwDiagFrame frame;
    cicfw_u32 deadline;
    unsigned count=0;
    int rc;
    if (identity) memset(identity,0,sizeof *identity);
    if (!t || !t->open || !t->send || !t->receive || !t->close ||
        !t->clock || !t->cancelled) return N47_FAILED;
    if (t->cancelled(ctx)) return N47_CANCELLED;
    if (!cicfw_n47_identity_allowed(0xf7,0x12,req,2)) return N47_FAILED;
    if (t->open(ctx,t->clock(ctx)+5000u)!=0) return N47_FAILED;
    cicfw_n47_start(&s,t->clock(ctx));
    deadline=s.started+3000u;
    if (t->cancelled(ctx)) s.state=N47_CANCELLED;
    else if (t->send(ctx,0x12,0xf7,req,2,deadline)!=0) s.state=N47_FAILED;
    while (s.state==N47_WAIT) {
        cicfw_n47_step(&s,t->clock(ctx),0,t->cancelled(ctx),0);
        if (s.state!=N47_WAIT) break;
        if (++count>64u) { s.state=N47_FAILED; break; }
        rc=t->receive(ctx,&frame,deadline);
        cicfw_n47_step(&s,t->clock(ctx),rc==1?&frame:0,t->cancelled(ctx),rc<0 || rc>1);
        if (s.state==N47_DONE && identity) {
            identity->source=frame.source;
            identity->target=frame.target;
            identity->size=frame.size;
            memcpy(identity->bytes,frame.bytes,frame.size);
        }
        if (rc==0 && s.state==N47_WAIT) s.state=N47_TIMEOUT;
    }
    t->close(ctx);
    return s.state;
}
#endif
