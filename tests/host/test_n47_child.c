#include <assert.h>
#include "../../examples/n47-sport/bridge_child.h"
int main(void)
{
    int fd[2],r,i;pid_t pid;N47BridgeChild c;
    assert(!n47_ipc_open(fd));
    pid=fork();assert(pid>=0);
    if(!pid){
        unsigned char p[N47_BRIDGE_SIZE];
        close(fd[0]);
        for(i=0;i<2000;i++){
            r=n47_ipc_receive(fd[1],p);
            if(r==1 && p[1]==N47_BRIDGE_STOP)_exit(0);
            if(r<0)_exit(2);
            usleep(1000);
        }
        _exit(3);
    }
    close(fd[1]);assert(!n47_child_adopt(&c,pid,fd[0]));
    assert(!n47_child_stop(&c));
    for(i=0;i<3000;i++){r=n47_child_poll(&c);if(r)break;usleep(1000);}
    assert(r==1 && c.pid==0 && c.fd==-1);
    assert(WIFEXITED(c.status) && WEXITSTATUS(c.status)==0);
    assert(n47_child_stop(&c)==-1);
    return 0;
}
