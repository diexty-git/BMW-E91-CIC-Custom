#include <assert.h>
#include "../../examples/n47-sport/native_lifecycle.h"
static int calls,exitcode;
static void noop(void *p){(void)p;}
static int recover_(void *p,const char *s,char *const a[]){
    pid_t pid;(void)p;(void)a;assert(!strcmp(s,"/test/n47-sport-recover"));calls++;
    pid=fork();if(!pid)_exit(exitcode);return (int)pid;
}
static int spawn_(void *p,const char *s,char *const a[],int fd){
    pid_t pid;(void)p;(void)s;(void)a;(void)fd;
    pid=fork();if(!pid)_exit(7);return (int)pid;
}
static int cancel_(void *p){(void)p;return 0;}
int main(void){
    CicFwHostV1 h={0};N47NativeMailbox m;N47NativeLifecycle l={0};
    h.abi_major=CICFW_MODULE_ABI_MAJOR;h.struct_size=sizeof h;
    h.capabilities=CICFW_HOST_CAP_KEY|CICFW_HOST_CAP_VISIBILITY;
    h.enter_fullscreen=noop;h.request_leave_fullscreen=noop;h.spawn_logged=recover_;
    h.spawn_logged_ipc=spawn_;h.dir=h.data_dir=h.gfx_library="/test";
    assert(!n47_mailbox_init(&m));
    assert(!n47_native_lifecycle(&h,&m,&l,cancel_,NULL));
    assert(calls==1 && l.recovery_result==1 && !l.recovery_pid && !l.renderer.pid);
    exitcode=1;
    assert(n47_native_lifecycle(&h,&m,&l,cancel_,NULL)==-1 && l.blocked);
    assert(n47_native_lifecycle(&h,&m,&l,cancel_,NULL)==-1 && calls==2);
    n47_mailbox_destroy(&m);return 0;
}
