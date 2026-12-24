#ifndef N47_BRIDGE_IPC_H
#define N47_BRIDGE_IPC_H
#include "bridge_protocol.h"
#include <sys/types.h>
#include <sys/socket.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
/* Private inherited datagram pair. Owner closes unused ends after spawn.
 * No filesystem endpoint. On send failure owner must stop child separately. */
static int n47_ipc_open(int fd[2])
{
    int i,flags;
    if(!fd)return -1;
    fd[0]=fd[1]=-1;
    if(socketpair(AF_UNIX,SOCK_DGRAM,0,fd))return -1;
    for(i=0;i<2;i++){
        flags=fcntl(fd[i],F_GETFL,0);
        if(flags<0 || fcntl(fd[i],F_SETFL,flags|O_NONBLOCK)<0){
            close(fd[0]);close(fd[1]);fd[0]=fd[1]=-1;return -1;
        }
    }
    return 0;
}
static int n47_ipc_send(int fd,const unsigned char *p)
{
    CicFwKeyEventV1 k;unsigned visible;
    if(n47_bridge_decode(p,N47_BRIDGE_SIZE,&k,&visible)<0)return -1;
    return send(fd,p,N47_BRIDGE_SIZE,0)==N47_BRIDGE_SIZE?0:-1;
}
static int n47_ipc_receive(int fd,unsigned char *p)
{
    unsigned char buf[N47_BRIDGE_SIZE+1];ssize_t n;
    CicFwKeyEventV1 k;unsigned visible;
    if(!p)return -1;
    n=recv(fd,buf,sizeof buf,0);
    if(n<0 && (errno==EAGAIN || errno==EWOULDBLOCK))return 0;
    if(n!=N47_BRIDGE_SIZE || n47_bridge_decode(buf,N47_BRIDGE_SIZE,&k,&visible)<0)return -1;
    memcpy(p,buf,N47_BRIDGE_SIZE);return 1;
}
#endif
