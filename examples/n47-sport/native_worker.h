#ifndef N47_NATIVE_WORKER_H
#define N47_NATIVE_WORKER_H
#include "native_pump.h"
#include <time.h>
/* Control owner starts with an already spawned waitable child.
 * Cancellation uses a separate mutex; HMI must not call join or cancel directly.
 * A negative result leaves unreaped child ownership with caller after join. */
typedef struct {
    pthread_t thread;pthread_mutex_t lock;
    N47NativeMailbox *mailbox;N47BridgeChild child;
    int cancel,finished,result;
} N47NativeWorker;
static void *n47_worker_main(void *arg)
{
    N47NativeWorker *w=arg;struct timespec t;unsigned now;int r,cancel;
    for(;;){
        if(clock_gettime(CLOCK_MONOTONIC,&t)){r=-1;break;}
        now=(unsigned)t.tv_sec*1000u+(unsigned)t.tv_nsec/1000000u;
        pthread_mutex_lock(&w->lock);cancel=w->cancel;pthread_mutex_unlock(&w->lock);
        r=n47_native_pump(w->mailbox,&w->child,now,cancel);
        if(r)break;
        usleep(10000);
    }
    pthread_mutex_lock(&w->lock);w->result=r;w->finished=1;pthread_mutex_unlock(&w->lock);
    return NULL;
}
static int n47_worker_start(N47NativeWorker *w,N47NativeMailbox *m,pid_t pid,int fd)
{
    if(!w || !m)return -1;
    memset(w,0,sizeof *w);
    if(n47_child_adopt(&w->child,pid,fd))return -1;
    w->mailbox=m;
    if(pthread_mutex_init(&w->lock,NULL))return -1;
    if(pthread_create(&w->thread,NULL,n47_worker_main,w)){
        pthread_mutex_destroy(&w->lock);return -1;
    }
    return 0;
}
static void n47_worker_cancel(N47NativeWorker *w)
{pthread_mutex_lock(&w->lock);w->cancel=1;pthread_mutex_unlock(&w->lock);}
static int n47_worker_join(N47NativeWorker *w)
{
    if(pthread_join(w->thread,NULL))return -1;
    pthread_mutex_destroy(&w->lock);return w->result;
}
#endif
