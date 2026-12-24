#ifndef N47_NATIVE_LAUNCH_H
#define N47_NATIVE_LAUNCH_H
#include "native_worker.h"
#include <stdio.h>
/* Worker/control thread only. On success child owns fd[0]; on failure no child
 * was spawned. Caller must supervise/reap before releasing host lease. */
static int n47_native_launch(const CicFwHostV1 *h,N47BridgeChild *child)
{
    char path[512],*argv[4];int fd[2],n,pid;
    if(!child || !n47_native_supported(h) ||
       h->struct_size<offsetof(CicFwHostV1,spawn_logged_ipc)+sizeof h->spawn_logged_ipc ||
       !h->spawn_logged_ipc || h->dir[0]!='/' || h->data_dir[0]!='/')return -1;
    n=snprintf(path,sizeof path,"%s/n47-sport-smoke",h->dir);
    if(n<0 || (unsigned)n>=sizeof path)return -1;
    if(n47_ipc_open(fd))return -1;
    if(fd[0]<3 || fd[1]<3 || fcntl(fd[0],F_SETFD,FD_CLOEXEC)<0 ||
       fcntl(fd[1],F_SETFD,FD_CLOEXEC)<0){
        close(fd[0]);close(fd[1]);return -1;
    }
    argv[0]=path;argv[1]=(char *)h->data_dir;argv[2]=(char *)"3";argv[3]=NULL;
    pid=h->spawn_logged_ipc(h->ctx,path,argv,fd[1]);
    close(fd[1]);
    if(pid<=0){close(fd[0]);return -1;}
    return n47_child_adopt(child,(pid_t)pid,fd[0]);
}
#endif
