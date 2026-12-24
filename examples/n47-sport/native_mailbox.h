#ifndef N47_NATIVE_MAILBOX_H
#define N47_NATIVE_MAILBOX_H
#include "native_events.h"
#include <pthread.h>
/* HMI owns failed flag; worker never reads it. On any negative event result
 * caller must request leave and arrange independent worker cancellation.
 * Worker may hold lock only for bounded queue operations, never IPC or I/O. */
typedef struct {pthread_mutex_t lock;N47BridgeQueue queue;int failed;} N47NativeMailbox;
static int n47_mailbox_init(N47NativeMailbox *m)
{
    if(!m)return -1;
    n47_bridge_queue_init(&m->queue);m->failed=0;
    return pthread_mutex_init(&m->lock,NULL)?-1:0;
}
static int n47_mailbox_event(N47NativeMailbox *m,uint32_t kind,uint32_t id,const void *parcel)
{
    int r;
    if(!m || m->failed)return -1;
    if(pthread_mutex_trylock(&m->lock)){m->failed=1;return -1;}
    r=n47_native_event(&m->queue,kind,id,parcel);
    pthread_mutex_unlock(&m->lock);
    if(r<0)m->failed=1;
    return r;
}
static int n47_mailbox_pop(N47NativeMailbox *m,unsigned char *p)
{
    int r;
    if(!m || pthread_mutex_lock(&m->lock))return -1;
    r=n47_bridge_queue_pop(&m->queue,p);
    pthread_mutex_unlock(&m->lock);return r;
}
/* Worker/control thread only. Clear pending events and make STOP terminal. */
static int n47_mailbox_stop(N47NativeMailbox *m)
{
    unsigned char p[N47_BRIDGE_SIZE];int r=0;
    if(!m || pthread_mutex_lock(&m->lock))return -1;
    if(!m->queue.stopped){
        n47_bridge_control(N47_BRIDGE_STOP,0,p);
        r=n47_bridge_queue_push(&m->queue,p);
    }
    pthread_mutex_unlock(&m->lock);return r<0?-1:0;
}
static void n47_mailbox_destroy(N47NativeMailbox *m)
{ pthread_mutex_destroy(&m->lock); }
#endif
