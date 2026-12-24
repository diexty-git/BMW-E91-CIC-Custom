#ifndef N47_NATIVE_CLEANUP_H
#define N47_NATIVE_CLEANUP_H
#include "bridge_child.h"
/* Worker only, exclusive ownership of a freshly spawned waitable child.
 * Bounded emergency cleanup, never signal after ECHILD or successful reap.
 * Return -1 with ownership retained if the OS cannot confirm termination. */
static int n47_native_cleanup(N47BridgeChild *c)
{
    int r,i;
    if(!c)return -1;
    if(c->pid==0)return 0;
    r=n47_child_poll(c);
    if(r)return c->pid==0?0:-1;
    if(kill(c->pid,SIGKILL) && errno!=ESRCH)return -1;
    for(i=0;i<200;i++){
        r=n47_child_poll(c);
        if(r)return c->pid==0?0:-1;
        usleep(10000);
    }
    return -1;
}
#endif
