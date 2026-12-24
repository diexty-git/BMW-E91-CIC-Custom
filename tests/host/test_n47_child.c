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
    assert(!n47_child_stop(&c,0u));
    for(i=0;i<3000;i++){r=n47_child_poll(&c);if(r)break;usleep(1000);}
    assert(r==1 && c.pid==0 && c.fd==-1);
    assert(WIFEXITED(c.status) && WEXITSTATUS(c.status)==0);
    assert(n47_child_stop(&c,0u)==-1);
    assert(!n47_ipc_open(fd));
    {
        int ready[2];char b;
        assert(!pipe(ready));
        pid=fork();assert(pid>=0);
        if(!pid){
            close(ready[0]);close(fd[0]);
            signal(SIGTERM,SIG_IGN);
            if(write(ready[1],"R",1)!=1)_exit(4);
            close(ready[1]);
            for(;;)pause();
        }
        close(ready[1]);close(fd[1]);
        assert(read(ready[0],&b,1)==1);close(ready[0]);
        assert(!n47_child_adopt(&c,pid,fd[0]));
        assert(!n47_child_stop(&c,100u));
        assert(!n47_child_tick(&c,1099u) && c.stopping==1);
        assert(!n47_child_tick(&c,1100u) && c.stopping==2);
        assert(!n47_child_tick(&c,2100u) && c.stopping==3);
        for(i=0;i<3000;i++){r=n47_child_poll(&c);if(r)break;usleep(1000);}
        assert(r==1 && WIFSIGNALED(c.status) && WTERMSIG(c.status)==SIGKILL);
    }
    return 0;
}
