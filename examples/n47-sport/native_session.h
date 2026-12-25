#ifndef N47_NATIVE_SESSION_H
#define N47_NATIVE_SESSION_H
#include "native_launch.h"
#include "native_cleanup.h"
/* Distinguish a failed launch (no child adopted) from lost supervision. */
#define N47_SESSION_NOT_STARTED (-2)
/* Worker-only synchronous session: no second thread creation after spawn.
 * Caller owns mailbox and host lease throughout. On error with child.pid > 0
 * caller retains supervision responsibility. */
static int n47_native_session(const CicFwHostV1 *h,N47NativeMailbox *m,
    N47BridgeChild *child,int (*cancel)(void *),void *ctx)
{
    struct timespec t;unsigned now;int r;
    if(!m || !child || !cancel)return -1;
    memset(child,0,sizeof *child);child->fd=-1;
    if(cancel(ctx))return 0;
    if(n47_native_launch(h,child))return N47_SESSION_NOT_STARTED;
    for(;;){
        if(clock_gettime(CLOCK_MONOTONIC,&t)){n47_native_cleanup(child);return -1;}
        now=(unsigned)t.tv_sec*1000u+(unsigned)t.tv_nsec/1000000u;
        r=n47_native_pump(m,child,now,cancel(ctx));
        if(r){if(r<0)n47_native_cleanup(child);return r;}
        usleep(10000);
    }
}
#endif
