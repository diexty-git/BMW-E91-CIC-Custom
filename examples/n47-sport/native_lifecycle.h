#ifndef N47_NATIVE_LIFECYCLE_H
#define N47_NATIVE_LIFECYCLE_H
#include "native_session.h"
#include "native_recover_run.h"
typedef struct {
    N47BridgeChild renderer;
    pid_t recovery_pid;
    int session_result,recovery_result,blocked;
} N47NativeLifecycle;
/* Worker only. Zero-initialize once. Never reuse after unresolved failure.
 * Host lease remains with caller until all child ownership is resolved. */
static int n47_native_lifecycle(const CicFwHostV1 *h,N47NativeMailbox *m,
    N47NativeLifecycle *l,int (*cancel)(void *),void *ctx)
{
    if(!l || l->blocked || l->renderer.pid || l->recovery_pid ||
       !h || !m || !cancel)return -1;
    l->session_result=n47_native_session(h,m,&l->renderer,cancel,ctx);
    l->recovery_result=n47_recover_run(h,&l->renderer,l->session_result,&l->recovery_pid);
    if(l->session_result<0 || l->renderer.pid || l->recovery_pid ||
       l->recovery_result<0){l->blocked=1;return -1;}
    return 0;
}
#endif
