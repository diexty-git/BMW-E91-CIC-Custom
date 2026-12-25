#include <assert.h>
#include "../../examples/n47-sport/native_module.c"
static int recoveries,attempts;
static int leaves,ready[2],clears,entries;
static void clear_(void *ctx){(void)ctx;clears++;}
static void enter_(void *ctx){(void)ctx;entries++;}
static void noop(void *p){(void)p;}
static void leave_(void *p){(void)p;leaves++;}
static int oldspawn(void *p,const char *s,char *const a[]){pid_t pid;(void)p;(void)a;
    assert(!strcmp(s,"/test/n47-sport-recover"));recoveries++;
    pid=fork();if(!pid)_exit(0);
    return (int)pid;}
static int spawn_(void *p,const char *s,char *const a[],int fd){
    pid_t pid;(void)p;(void)s;(void)a;
    if(++attempts==1)return -1;
    pid=fork();if(!pid){
    signal(SIGTERM,SIG_IGN);(void)fd;
    if(write(ready[1],"R",1)!=1)_exit(3);
    alarm(8);for(;;)pause();}return (int)pid;
}
static int (*poll_)(void *);
static void register_(void *ctx,int (*fn)(void *)){(void)ctx;poll_=fn;}
static void message_(void *ctx,const char *s){(void)ctx;assert(strstr(s,"retry"));}
int main(void){
    const CicFwModuleV1 *m=cicfw_module_query();
    CicFwHostV1 h={0};void *self=NULL;int i;
    h.set_shutdown_poll=register_;h.require_restart_after_shutdown=noop;h.set_message=message_;
    h.abi_major=CICFW_MODULE_ABI_MAJOR;h.struct_size=sizeof h;
    h.capabilities=CICFW_HOST_CAP_KEY|CICFW_HOST_CAP_VISIBILITY;
    h.clear_pending_leave=clear_;h.enter_fullscreen=enter_;h.request_leave_fullscreen=leave_;h.spawn_logged=oldspawn;
    h.spawn_logged_ipc=spawn_;h.dir=h.data_dir=h.gfx_library="/test";
    /* Simulate an unconfirmed kill across the millisecond counter wrap. */
    {
        N47BridgeChild child;
        int fds[2];
        pid_t pid;
        assert(!pipe(fds));
        pid=fork();
        if(!pid){alarm(8);for(;;)pause();}
        assert(pid>0 && !n47_child_adopt(&child,pid,fds[0]));
        close(fds[1]);
        child.stopping=3;child.started=0u-1000u;
        assert(n47_child_tick(&child,999u)==0);
        assert(n47_child_tick(&child,1000u)==-1 && child.pid==pid);
        assert(!n47_native_cleanup(&child) && child.reaped && !child.pid);
    }
    assert(!pipe(ready));
    assert(!fcntl(ready[0],F_SETFL,O_NONBLOCK));
    assert(!m->init(&h,&self) && poll_);
    assert(m->select(self,0)==CICFW_SEL_STAY);
    for(i=0;i<5000 && entries==1;i++){
        usleep(1000);
        assert(m->select(self,0)==CICFW_SEL_STAY);
    }
    assert(entries==2 && clears==1);
    {char b;for(i=0;i<2000;i++){if(read(ready[0],&b,1)==1)break;usleep(1000);}assert(i<2000 && b=='R');}
    assert(!poll_(self));
    for(i=0;i<6000 && poll_(self)!=1;i++)usleep(1000);
    assert(i<6000 && attempts==2 && recoveries==1);
    assert(control.lifecycle.renderer.reaped);
    assert(WIFSIGNALED(control.lifecycle.renderer.status));
    assert(WTERMSIG(control.lifecycle.renderer.status)==SIGKILL);
    assert(!control.lifecycle.renderer.pid && !control.lifecycle.recovery_pid);
    m->shutdown(self);
    close(ready[0]);close(ready[1]);return 0;
}
