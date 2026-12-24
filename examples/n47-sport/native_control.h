#ifndef N47_NATIVE_CONTROL_H
#define N47_NATIVE_CONTROL_H
#include "native_lifecycle.h"
/* One-shot control. HMI uses trylock only; contention fails closed.
 * Worker owns lifecycle; caller joins outside HMI before destroying. */
typedef struct {
    pthread_mutex_t lock;pthread_t thread;
    N47NativeMailbox mailbox;N47NativeLifecycle lifecycle;
    const CicFwHostV1 *host;int cancel,done,result;
} N47NativeControl;
static int n47_control_cancelled(void *p)
{
    N47NativeControl *c=p;int r;
    pthread_mutex_lock(&c->lock);r=c->cancel;pthread_mutex_unlock(&c->lock);return r;
}
static void *n47_control_main(void *p)
{
    N47NativeControl *c=p;
    int r=n47_native_lifecycle(c->host,&c->mailbox,&c->lifecycle,n47_control_cancelled,c);
    c->host->request_leave_fullscreen(c->host->ctx);
    pthread_mutex_lock(&c->lock);c->result=r;c->done=1;pthread_mutex_unlock(&c->lock);
    return NULL;
}
static int n47_control_start(N47NativeControl *c,const CicFwHostV1 *h)
{
    if(!c || !n47_native_supported(h))return -1;
    memset(c,0,sizeof *c);c->host=h;
    if(pthread_mutex_init(&c->lock,NULL))return -1;
    if(n47_mailbox_init(&c->mailbox)){pthread_mutex_destroy(&c->lock);return -1;}
    if(pthread_create(&c->thread,NULL,n47_control_main,c)){
        n47_mailbox_destroy(&c->mailbox);pthread_mutex_destroy(&c->lock);return -1;
    }
    return 0;
}
/* Nonblocking cancellation request. Retry on contention from control owner. */
static int n47_control_cancel(N47NativeControl *c)
{
    if(pthread_mutex_trylock(&c->lock))return -1;
    c->cancel=1;pthread_mutex_unlock(&c->lock);return 0;
}
static int n47_control_join(N47NativeControl *c)
{
    if(pthread_join(c->thread,NULL))return -1;
    if(c->lifecycle.renderer.pid || c->lifecycle.recovery_pid)return -1;
    n47_mailbox_destroy(&c->mailbox);pthread_mutex_destroy(&c->lock);
    return c->result;
}
#endif
