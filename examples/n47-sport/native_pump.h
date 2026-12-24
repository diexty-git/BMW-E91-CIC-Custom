#ifndef N47_NATIVE_PUMP_H
#define N47_NATIVE_PUMP_H
#include "native_mailbox.h"
#include "bridge_child.h"
/* Worker-only pump. Caller supplies monotonic time and independent cancel.
 * Returns 1 reaped, 0 running, -1 supervision error. */
static int n47_native_pump(N47NativeMailbox *m,N47BridgeChild *c,unsigned now,int cancel)
{
    unsigned char p[N47_BRIDGE_SIZE];unsigned i;int r;
    if(!m || !c)return -1;
    r=n47_child_tick(c,now);
    if(r)return r;
    if(cancel)return n47_child_stop(c,now);
    if(c->stopping)return 0;
    for(i=0;i<N47_BRIDGE_CAP;i++){
        r=n47_mailbox_pop(m,p);
        if(r<0)return n47_child_stop(c,now);
        if(!r)return 0;
        if(p[1]==N47_BRIDGE_STOP || (p[1]==N47_BRIDGE_VISIBLE && !p[2]))
            return n47_child_stop(c,now);
        if(n47_ipc_send(c->fd,p))return n47_child_stop(c,now);
    }
    return 0;
}
#endif
