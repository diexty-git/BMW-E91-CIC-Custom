#include <assert.h>
#include "../../examples/n47-sport/bridge_ipc.h"
int main(void)
{
    int fd[2];unsigned char p[9],out[8];
    CicFwKeyEventV1 k={sizeof k,CICFW_KEY_BACK,1,1};
    assert(!n47_ipc_open(fd));
    assert(n47_ipc_receive(fd[1],out)==0);
    assert(!n47_bridge_encode_key(&k,p));
    assert(!n47_ipc_send(fd[0],p));
    assert(n47_ipc_receive(fd[1],out)==1 && !memcmp(p,out,8));
    p[8]=0;
    assert(send(fd[0],p,9,0)==9);
    assert(n47_ipc_receive(fd[1],out)==-1);
    assert(!n47_bridge_control(N47_BRIDGE_STOP,0,p));
    assert(!n47_ipc_send(fd[0],p));
    assert(n47_ipc_receive(fd[1],out)==1 && out[1]==N47_BRIDGE_STOP);
    close(fd[0]);close(fd[1]);return 0;
}
