#include <assert.h>
#include "../../examples/n47-sport/native_module.c"
static int leaves,ready[2],clears,entries;
static void clear_(void *ctx){(void)ctx;clears++;}
static void enter_(void *ctx){(void)ctx;entries++;}
static void noop(void *p){(void)p;}
static void leave_(void *p){(void)p;leaves++;}
static int oldspawn(void *p,const char *s,char *const a[]){(void)p;(void)s;(void)a;return -1;}
static int spawn_(void *p,const char *s,char *const a[],int fd){
    pid_t pid;(void)p;(void)s;(void)a;
    pid=fork();if(!pid){unsigned char b[8];int i;
    if(write(ready[1],"R",1)!=1)_exit(3);
    for(i=0;i<3000;i++){if(n47_ipc_receive(fd,b)==1 && b[1]==N47_BRIDGE_STOP)_exit(0);usleep(1000);}
    _exit(2);}return (int)pid;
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
    assert(!pipe(ready));
    assert(!fcntl(ready[0],F_SETFL,O_NONBLOCK));
    assert(!m->init(&h,&self) && poll_);
    assert(m->select(self,0)==CICFW_SEL_STAY);
    {char b;for(i=0;i<2000;i++){if(read(ready[0],&b,1)==1)break;usleep(1000);}assert(i<2000 && b=='R');}
    assert(m->event(self,CICFW_MOD_EV_VISIBILITY,1,NULL)==1);
    assert(m->select(self,0)==CICFW_SEL_STAY && entries==1);
    assert(m->event(self,CICFW_MOD_EV_VISIBILITY,0,NULL)==1);
    for(i=0;i<5000 && entries==1;i++){
        usleep(1000);
        assert(m->select(self,0)==CICFW_SEL_STAY);
    }
    assert(entries==2 && clears==1);
    {char b;for(i=0;i<2000;i++){if(read(ready[0],&b,1)==1)break;usleep(1000);}assert(i<2000 && b=='R');}
    assert(!pthread_mutex_lock(&control.lock));
    assert(!poll_(self));
    pthread_mutex_unlock(&control.lock);
    for(i=0;i<5000 && poll_(self)!=1;i++)usleep(1000);
    assert(i<5000 && poll_(self)==1);
    m->shutdown(self);
    close(ready[0]);close(ready[1]);return 0;
}
