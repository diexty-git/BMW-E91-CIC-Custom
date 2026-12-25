#ifndef N47_NATIVE_CONTROL_H
#define N47_NATIVE_CONTROL_H
#include "native_lifecycle.h"
/* One-shot control. HMI uses trylock only; contention fails closed.
 * Worker owns lifecycle; caller joins outside HMI before destroying. */
typedef struct {
    pthread_mutex_t lock;pthread_t thread;
    N47NativeMailbox mailbox;N47NativeLifecycle lifecycle;
    const CicFwHostV1 *host;int cancel_fd[2];int done,result,leave_revoked,cancel_seen;
} N47NativeControl;
static int n47_control_cancelled(void *p)
{
    N47NativeControl *c=p;unsigned char b;ssize_t r;
    if(c->cancel_seen)return 1;
    r=read(c->cancel_fd[0],&b,1);
    /* Worker-owned latch: a byte cancels even if a fork inherited the writer. */
    if(r>=0 || (errno!=EAGAIN && errno!=EWOULDBLOCK && errno!=EINTR))c->cancel_seen=1;
    return c->cancel_seen;
}
static void *n47_control_main(void *p)
{
    N47NativeControl *c=p;
    int r=n47_native_lifecycle(c->host,&c->mailbox,&c->lifecycle,n47_control_cancelled,c);
    pthread_mutex_lock(&c->lock);
    if(!c->leave_revoked)c->host->request_leave_fullscreen(c->host->ctx);
    c->result=r;c->done=1;pthread_mutex_unlock(&c->lock);
    return NULL;
}
static int n47_control_start(N47NativeControl *c,const CicFwHostV1 *h)
{
    if(!c || !n47_native_supported(h))return -1;
    memset(c,0,sizeof *c);c->host=h;
    if(pipe(c->cancel_fd))return -1;
    if(fcntl(c->cancel_fd[0],F_SETFL,O_NONBLOCK)<0 ||
       fcntl(c->cancel_fd[1],F_SETFL,O_NONBLOCK)<0 ||
       fcntl(c->cancel_fd[0],F_SETFD,FD_CLOEXEC)<0 ||
       fcntl(c->cancel_fd[1],F_SETFD,FD_CLOEXEC)<0){
        close(c->cancel_fd[0]);close(c->cancel_fd[1]);return -1;
    }
    if(pthread_mutex_init(&c->lock,NULL)){close(c->cancel_fd[0]);close(c->cancel_fd[1]);return -1;}
    if(n47_mailbox_init(&c->mailbox)){pthread_mutex_destroy(&c->lock);close(c->cancel_fd[0]);close(c->cancel_fd[1]);return -1;}
    if(pthread_create(&c->thread,NULL,n47_control_main,c)){
        n47_mailbox_destroy(&c->mailbox);pthread_mutex_destroy(&c->lock);close(c->cancel_fd[0]);close(c->cancel_fd[1]);return -1;
    }
    return 0;
}
/* Single control owner signals before closing; worker latches cancellation. */
static int n47_control_cancel(N47NativeControl *c)
{
    if(c->cancel_fd[1]>=0){
        int fd=c->cancel_fd[1];unsigned char b=1;ssize_t r;int i;
        for(i=0;i<4;i++){r=write(fd,&b,1);if(r>=0 || errno!=EINTR)break;}
        if(r<0 && errno!=EAGAIN && errno!=EWOULDBLOCK)return -1;
        c->cancel_fd[1]=-1;return close(fd);
    }
    return 0;
}
/* HMI owner only, after successful start and before join.
 * Hidden view or invalid/contended mailbox cancels independently of queue. */
static int n47_control_event(N47NativeControl *c,uint32_t kind,uint32_t id,const void *parcel)
{
    int r;
    if(!c || c->cancel_fd[1]<0)return -1;
    if(kind==CICFW_MOD_EV_VISIBILITY && id==0 && !parcel){
        return n47_control_cancel(c)?-1:1;
    }
    r=n47_mailbox_event(&c->mailbox,kind,id,parcel);
    if(r<0)n47_control_cancel(c);
    return r;
}
/* Nonblocking revocation attempt. Failure means shutdown is NOT safe yet. */
static int n47_control_revoke_leave(N47NativeControl *c)
{
    if(!c || pthread_mutex_trylock(&c->lock))return -1;
    c->leave_revoked=1;pthread_mutex_unlock(&c->lock);return 0;
}
/* HMI-safe observation only. No join or child inspection on HMI. */
static int n47_control_status(N47NativeControl *c,int *result)
{
    int done;
    if(!c || !result)return -1;
    if(pthread_mutex_trylock(&c->lock))return 0;
    done=c->done;
    if(done)*result=c->result;
    pthread_mutex_unlock(&c->lock);
    return done;
}
static int n47_control_join(N47NativeControl *c)
{
    if(pthread_join(c->thread,NULL))return -1;
    if(c->lifecycle.renderer.pid || c->lifecycle.recovery_pid)return -1;
    n47_control_cancel(c);close(c->cancel_fd[0]);
    n47_mailbox_destroy(&c->mailbox);pthread_mutex_destroy(&c->lock);
    /* Only report a retryable launch failure after successful join and
     * resource release. ECHILD and recovery failures stay blocked. */
    if(c->lifecycle.session_result==N47_SESSION_NOT_STARTED)
        return N47_SESSION_NOT_STARTED;
    return c->result;
}
#endif
