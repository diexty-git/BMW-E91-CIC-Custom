#include <assert.h>
#include "../../examples/n47-sport/native_worker.h"
int main(void){
    N47NativeMailbox m;N47NativeWorker w;int fd[2],i,r;pid_t pid;
    unsigned char p[8];
    assert(!n47_native_supported(NULL));
    assert(!n47_mailbox_init(&m));assert(!n47_ipc_open(fd));
    pid=fork();assert(pid>=0);
    if(!pid){
        close(fd[0]);
        for(i=0;i<3000;i++){
            r=n47_ipc_receive(fd[1],p);
            if(r==1 && p[1]==N47_BRIDGE_STOP)_exit(0);
            if(r<0)_exit(2);
            usleep(1000);
        }
        _exit(3);
    }
    close(fd[1]);
    assert(n47_mailbox_event(&m,CICFW_MOD_EV_VISIBILITY,1,NULL)==1);
    assert(!n47_worker_start(&w,&m,pid,fd[0]));
    n47_worker_cancel(&w);
    assert(n47_worker_join(&w)==1);
    assert(w.child.pid==0 && WIFEXITED(w.child.status) && WEXITSTATUS(w.child.status)==0);
    assert(!n47_mailbox_stop(&m));
    n47_mailbox_destroy(&m);return 0;
}
