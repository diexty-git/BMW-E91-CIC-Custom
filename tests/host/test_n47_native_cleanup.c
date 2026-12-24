#include <assert.h>
#include "../../examples/n47-sport/native_cleanup.h"
int main(void){
    N47BridgeChild c;int fd[2];pid_t pid;
    assert(!n47_ipc_open(fd));pid=fork();assert(pid>=0);
    if(!pid){close(fd[0]);for(;;)pause();}
    close(fd[1]);assert(!n47_child_adopt(&c,pid,fd[0]));
    assert(!n47_native_cleanup(&c));
    assert(c.pid==0 && c.fd==-1 && WIFSIGNALED(c.status) && WTERMSIG(c.status)==SIGKILL);
    assert(!n47_native_cleanup(&c));return 0;
}
