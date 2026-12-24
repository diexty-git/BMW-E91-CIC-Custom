#include <assert.h>
#include "../../examples/n47-sport/native_launch.h"
static void noop(void *p){(void)p;}
static int oldspawn(void *p,const char *s,char *const a[]){(void)p;(void)s;(void)a;return -1;}
static int spawn_(void *p,const char *s,char *const a[],int fd){
    pid_t pid; (void)p;
    assert(!strcmp(s,"/test/n47-sport-smoke") && !strcmp(a[2],"3"));
    assert(fcntl(fd,F_GETFD)&FD_CLOEXEC);
    pid=fork();
    if(pid==0){
        unsigned char b[8];int i;
        for(i=0;i<3000;i++){if(n47_ipc_receive(fd,b)==1 && b[1]==N47_BRIDGE_STOP)_exit(0);usleep(1000);}
        _exit(2);
    }
    return (int)pid;
}
int main(void){
    CicFwHostV1 h={0};N47BridgeChild c;N47NativeMailbox m;N47NativeWorker w;
    assert(n47_native_launch(&h,&c)<0);
    h.abi_major=CICFW_MODULE_ABI_MAJOR;h.struct_size=sizeof h;
    h.capabilities=CICFW_HOST_CAP_KEY|CICFW_HOST_CAP_VISIBILITY;
    h.enter_fullscreen=noop;h.request_leave_fullscreen=noop;h.spawn_logged=oldspawn;
    h.dir=h.data_dir=h.gfx_library="/test";
    assert(n47_native_launch(&h,&c)<0);
    h.spawn_logged_ipc=spawn_;
    assert(!n47_native_launch(&h,&c));
    assert(!n47_mailbox_init(&m));
    assert(n47_mailbox_event(&m,CICFW_MOD_EV_VISIBILITY,1,NULL)==1);
    assert(!n47_worker_start(&w,&m,c.pid,c.fd));
    n47_worker_cancel(&w);assert(n47_worker_join(&w)==1);
    assert(WIFEXITED(w.child.status) && WEXITSTATUS(w.child.status)==0);
    assert(!n47_mailbox_stop(&m));n47_mailbox_destroy(&m);return 0;
}
