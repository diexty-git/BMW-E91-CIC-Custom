#ifndef N47_BRIDGE_CHILD_H
#define N47_BRIDGE_CHILD_H
#include "bridge_ipc.h"
#include <sys/wait.h>
#include <signal.h>
/* Worker-owned, only adopt a freshly spawned, waitable child.
 * Never use PID after reaping or ECHILD. No blocking wait. */
typedef struct {pid_t pid;int fd,stopping,status,reaped; unsigned started;} N47BridgeChild;
static int n47_child_adopt(N47BridgeChild *c,pid_t pid,int fd)
{
    if(!c || pid<=0 || fd<0)return -1;
    c->pid=pid;c->fd=fd;c->stopping=0;c->status=0;c->reaped=0;c->started=0;return 0;
}
static int n47_child_poll(N47BridgeChild *c)
{
    pid_t r;
    if(!c || c->pid<=0)return -1;
    r=waitpid(c->pid,&c->status,WNOHANG);
    if(!r || (r<0 && errno==EINTR))return 0;
    if(r<0 && errno!=ECHILD)return -1;
    close(c->fd);c->fd=-1;c->pid=0;
    c->reaped=(r>0);
    return r<0?-1:1;
}
static int n47_child_stop(N47BridgeChild *c,unsigned now)
{
    unsigned char p[N47_BRIDGE_SIZE];
    int r;
    if(!c || c->pid<=0)return -1;
    r=n47_child_poll(c);
    if(r)return r;
    if(c->stopping)return 0;
    c->stopping=1;c->started=now;
    n47_bridge_control(N47_BRIDGE_STOP,0,p);
    if(n47_ipc_send(c->fd,p)) {
        if(kill(c->pid,SIGTERM) && errno!=ESRCH)return -1;
        c->stopping=2;
    }
    return 0;
}
/* Monotonic milliseconds, wrap-safe for short shutdown intervals.
 * Forced death requires separate graphics recovery verification. */
static int n47_child_tick(N47BridgeChild *c,unsigned now)
{
    int r=n47_child_poll(c);
    unsigned elapsed;
    if(r || !c->stopping)return r;
    elapsed=now-c->started;
    if(c->stopping==1 && elapsed>=1000u){
        if(kill(c->pid,SIGTERM) && errno!=ESRCH)return -1;
        c->stopping=2;c->started=now;
    } else if(c->stopping==2 && elapsed>=1000u){
        if(kill(c->pid,SIGKILL) && errno!=ESRCH)return -1;
        c->stopping=3;c->started=now;
    } else if(c->stopping==3 && elapsed>=2000u){
        /* Hand off to bounded emergency cleanup. Keep ownership until reaped. */
        return -1;
    }
    return 0;
}
#endif
