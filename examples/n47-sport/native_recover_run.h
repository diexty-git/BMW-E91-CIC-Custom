#ifndef N47_NATIVE_RECOVER_RUN_H
#define N47_NATIVE_RECOVER_RUN_H
#include "native_recovery_gate.h"
#include <stdio.h>
#include <stddef.h>
/* Worker only. Return 0 if skipped, 1 if helper succeeds, -1 on failure.
 * Keep outstanding PID with caller if termination cannot be confirmed. */
static int n47_recover_run(const CicFwHostV1 *h,const N47BridgeChild *renderer,
    int result,pid_t *pending)
{
    char path[512],*argv[2];int n,status,i;pid_t r;
    if(!pending || *pending)return -1;
    if(!n47_recovery_needed(renderer,result))return 0;
    if(!h || h->struct_size<offsetof(CicFwHostV1,spawn_logged)+sizeof h->spawn_logged ||
       !h->spawn_logged || !h->dir || h->dir[0]!='/')return -1;
    n=snprintf(path,sizeof path,"%s/n47-sport-recover",h->dir);
    if(n<0 || (unsigned)n>=sizeof path)return -1;
    argv[0]=path;argv[1]=NULL;
    r=h->spawn_logged(h->ctx,path,argv);
    if(r<=0)return -1;
    *pending=r;
    for(i=0;i<700;i++){
        r=waitpid(*pending,&status,WNOHANG);
        if(r>0){*pending=0;return i<500 && WIFEXITED(status) && WEXITSTATUS(status)==0?1:-1;}
        if(r<0 && errno!=EINTR){if(errno==ECHILD)*pending=0;return -1;}
        if(i==500 && kill(*pending,SIGKILL) && errno!=ESRCH)return -1;
        usleep(10000);
    }
    return -1;
}
#endif
