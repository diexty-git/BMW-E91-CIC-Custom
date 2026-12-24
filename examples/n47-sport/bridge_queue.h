#ifndef N47_BRIDGE_QUEUE_H
#define N47_BRIDGE_QUEUE_H
#include "bridge_protocol.h"
#define N47_BRIDGE_CAP 16u
/* Single owner only. No locks, allocations or I/O. Transport owner must
 * synchronize across threads. STOP is terminal; overflow fails closed. */
typedef struct {
    unsigned char data[N47_BRIDGE_CAP][N47_BRIDGE_SIZE];
    unsigned head,count,visible,stopped;
} N47BridgeQueue;
static void n47_bridge_queue_init(N47BridgeQueue *q)
{ memset(q,0,sizeof *q); }
static int n47_bridge_queue_push(N47BridgeQueue *q,const unsigned char *p)
{
    CicFwKeyEventV1 k;unsigned visible=0,tail;int kind;
    if(!q || q->stopped)return -1;
    kind=n47_bridge_decode(p,N47_BRIDGE_SIZE,&k,&visible);
    if(kind<0)return -1;
    if(kind==N47_BRIDGE_KEY && !q->visible)return 0;
    if(kind==N47_BRIDGE_STOP || kind==N47_BRIDGE_VISIBLE) {
        q->head=q->count=0;
        q->visible=kind==N47_BRIDGE_VISIBLE?visible:0;
        q->stopped=kind==N47_BRIDGE_STOP;
    }
    if(q->count==N47_BRIDGE_CAP) {
        q->head=0;q->count=1;q->visible=0;q->stopped=1;
        n47_bridge_control(N47_BRIDGE_STOP,0,q->data[0]);return -1;
    }
    tail=(q->head+q->count)%N47_BRIDGE_CAP;
    memcpy(q->data[tail],p,N47_BRIDGE_SIZE);q->count++;return 1;
}
static int n47_bridge_queue_pop(N47BridgeQueue *q,unsigned char *p)
{
    if(!q || !p)return -1;
    if(!q->count)return 0;
    memcpy(p,q->data[q->head],N47_BRIDGE_SIZE);
    q->head=(q->head+1)%N47_BRIDGE_CAP;q->count--;return 1;
}
#endif
