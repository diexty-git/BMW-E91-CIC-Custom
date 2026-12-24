#include <assert.h>
#include "../../examples/n47-sport/native_session.h"
static void noop(void *p){(void)p;}
static int oldspawn(void *p,const char *s,char *const a[]){(void)p;(void)s;(void)a;return -1;}
static int spawn_(void *p,const char *s,char *const a[],int fd){
    pid_t pid;(void)p;(void)s;(void)a;
    pid=fork();
    if(!pid){
        unsigned char b[8];int i;
        for(i=0;i<3000;i++){if(n47_ipc_receive(fd,b)==1 && b[1]==N47_BRIDGE_STOP)_exit(0);usleep(1000);}
        _exit(2);
    }
    return (int)pid;
}
static int cancel_(void *p){int *n=p;return ++*n>1;}
int main(void){
    CicFwHostV1 h={0};N47NativeMailbox m;N47BridgeChild c;int n=0;
    h.abi_major=CICFW_MODULE_ABI_MAJOR;h.struct_size=sizeof h;
    h.capabilities=CICFW_HOST_CAP_KEY|CICFW_HOST_CAP_VISIBILITY;
    h.enter_fullscreen=noop;h.request_leave_fullscreen=noop;h.spawn_logged=oldspawn;
    h.spawn_logged_ipc=spawn_;h.dir=h.data_dir=h.gfx_library="/test";
    assert(!n47_mailbox_init(&m));
    assert(n47_mailbox_event(&m,CICFW_MOD_EV_VISIBILITY,1,NULL)==1);
    assert(n47_native_session(&h,&m,&c,cancel_,&n)==1);
    assert(c.pid==0 && WIFEXITED(c.status) && WEXITSTATUS(c.status)==0);
    assert(n47_native_session(&h,&m,&c,cancel_,&n)==0 && c.pid==0);
    assert(!n47_mailbox_stop(&m));n47_mailbox_destroy(&m);return 0;
}
