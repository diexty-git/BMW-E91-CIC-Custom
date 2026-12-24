#ifndef N47_NATIVE_RECOVERY_GATE_H
#define N47_NATIVE_RECOVERY_GATE_H
#include "bridge_child.h"
/* Worker only. Require positive waitpid confirmation from this session.
 * ECHILD and launch failures are not proof of renderer termination. */
static int n47_recovery_needed(const N47BridgeChild *c,int session_result)
{
    if(!c || c->pid!=0 || c->fd!=-1 || !c->reaped || session_result==0)return 0;
    return WIFSIGNALED(c->status) ||
        (WIFEXITED(c->status) && WEXITSTATUS(c->status)!=0);
}
#endif
