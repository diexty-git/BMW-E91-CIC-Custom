#include <assert.h>
#include "../../examples/n47-sport/native_recovery_gate.h"
int main(void){
    N47BridgeChild c;int fd[2],r,i;pid_t pid;
    assert(!n47_ipc_open(fd));pid=fork();assert(pid>=0);
    if(!pid){close(fd[0]);_exit(7);}
    close(fd[1]);assert(!n47_child_adopt(&c,pid,fd[0]));
    assert(!n47_recovery_needed(&c,1));
    for(i=0;i<2000;i++){r=n47_child_poll(&c);if(r)break;usleep(1000);}
    assert(r==1 && n47_recovery_needed(&c,r));
    assert(n47_recovery_needed(&c,-1));
    c.reaped=0;assert(!n47_recovery_needed(&c,-1));c.reaped=1;
    assert(!n47_recovery_needed(&c,0));
    c.status=0;assert(!n47_recovery_needed(&c,1));return 0;
}
