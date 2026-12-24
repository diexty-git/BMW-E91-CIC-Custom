#ifndef N47_SPORT_QUEUE_WORKER_H
#define N47_SPORT_QUEUE_WORKER_H
#include "sport_save_queue.h"
/* Lifecycle owner starts and joins off renderer thread. One drain per job,
 * no polling; owner schedules another job for pending changes or retries. */
typedef struct {
    pthread_t thread;
    N47SaveQueue *queue;
    char dir[512];
    int running,result;
} N47QueueWorker;
static void *n47_queue_worker_main(void *arg)
{
    N47QueueWorker *w=arg;
    w->result=n47_save_queue_drain(w->queue,w->dir);
    return NULL;
}
static int n47_queue_worker_start(N47QueueWorker *w,N47SaveQueue *q,const char *dir)
{
    if(!w || w->running || !q || !dir || dir[0]!='/' || strlen(dir)>=sizeof w->dir) return -1;
    w->queue=q; strcpy(w->dir,dir); w->result=-1;
    if(pthread_create(&w->thread,NULL,n47_queue_worker_main,w)) return -1;
    w->running=1; return 0;
}
static int n47_queue_worker_join(N47QueueWorker *w)
{
    if(!w || !w->running || pthread_join(w->thread,NULL)) return -1;
    w->running=0; return w->result;
}
#endif
