#include <assert.h>
#include "../../examples/n47-sport/native_control.h"
static int leaves,ready[2];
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
int main(void){
    CicFwHostV1 h={0};N47NativeControl c;int result=-99,i;
    h.abi_major=CICFW_MODULE_ABI_MAJOR;h.struct_size=sizeof h;
    h.capabilities=CICFW_HOST_CAP_KEY|CICFW_HOST_CAP_VISIBILITY;
    h.enter_fullscreen=noop;h.request_leave_fullscreen=leave_;h.spawn_logged=oldspawn;
    h.spawn_logged_ipc=spawn_;h.dir=h.data_dir=h.gfx_library="/test";
    assert(!pipe(ready));
    assert(!fcntl(ready[0],F_SETFL,O_NONBLOCK));
    assert(!n47_control_start(&c,&h));
    {char b;for(i=0;i<2000;i++){if(read(ready[0],&b,1)==1)break;usleep(1000);}assert(i<2000 && b=='R');}
    assert(n47_control_event(&c,CICFW_MOD_EV_VISIBILITY,1,NULL)==1);
    assert(!pthread_mutex_lock(&c.lock));
    assert(n47_control_status(&c,&result)==0 && result==-99);
    assert(n47_control_revoke_leave(&c)==-1);
    assert(n47_control_event(&c,CICFW_MOD_EV_VISIBILITY,0,NULL)==1);
    assert(!n47_control_cancel(&c));
    pthread_mutex_unlock(&c.lock);
    for(i=0;i<5000 && !n47_control_status(&c,&result);i++)usleep(1000);
    assert(i<5000 && result==0);
    assert(!n47_control_join(&c) && leaves==1);
    assert(!n47_control_start(&c,&h));
    while(n47_control_revoke_leave(&c))usleep(1000);
    assert(!n47_control_cancel(&c));
    assert(!n47_control_join(&c) && leaves==1);close(ready[0]);close(ready[1]);return 0;
}
