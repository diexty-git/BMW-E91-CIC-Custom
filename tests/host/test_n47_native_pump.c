#include <assert.h>
#include "../../examples/n47-sport/native_pump.h"
int main(void){
    N47NativeMailbox m;N47BridgeChild c;int fd[2],i,r;pid_t pid;
    CicFwKeyEventV1 k={sizeof k,CICFW_KEY_PUSH,1,1};
    assert(!n47_native_supported(NULL));
    assert(!n47_mailbox_init(&m));assert(!n47_ipc_open(fd));
    pid=fork();assert(pid>=0);
    if(!pid){
        unsigned char p[8];int stage=0;
        close(fd[0]);
        for(i=0;i<3000;i++){
            r=n47_ipc_receive(fd[1],p);
            if(r<0)_exit(2);
            if(r==1){
                if(stage==0 && p[1]==N47_BRIDGE_VISIBLE && p[2]==1)stage++;
                else if(stage==1 && p[1]==N47_BRIDGE_KEY && p[2]==CICFW_KEY_PUSH)stage++;
                else if(stage==2 && p[1]==N47_BRIDGE_STOP)_exit(0);
                else _exit(3);
            }
            usleep(1000);
        }
        _exit(4);
    }
    close(fd[1]);assert(!n47_child_adopt(&c,pid,fd[0]));
    assert(n47_mailbox_event(&m,CICFW_MOD_EV_VISIBILITY,1,NULL)==1);
    assert(n47_mailbox_event(&m,CICFW_MOD_EV_KEY,k.key,&k)==1);
    assert(!n47_native_pump(&m,&c,0,0));
    assert(!n47_mailbox_stop(&m));
    assert(!n47_native_pump(&m,&c,1,0));
    for(i=0;i<3000;i++){r=n47_native_pump(&m,&c,1u+(unsigned)i,0);if(r)break;usleep(1000);}
    assert(r==1 && WIFEXITED(c.status) && WEXITSTATUS(c.status)==0);
    n47_mailbox_destroy(&m);return 0;
}
