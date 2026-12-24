#ifndef N47_SPORT_SAVE_QUEUE_H
#define N47_SPORT_SAVE_QUEUE_H
#include "sport_storage.h"
#include <pthread.h>
/* One renderer producer, one storage worker. No disk I/O under mutex.
 * Owner joins worker before destroying queue. */
typedef struct {
    pthread_mutex_t lock;
    N47SportConfig pending;
    unsigned queued;
} N47SaveQueue;
static int n47_save_queue_init(N47SaveQueue *q)
{
    if(!q) return -1;
    q->queued=0;
    return pthread_mutex_init(&q->lock,NULL);
}
static int n47_save_queue_submit(N47SaveQueue *q,const N47SportConfig *c)
{
    if(!q || !n47_config_valid(c) || pthread_mutex_lock(&q->lock)) return -1;
    q->pending=*c; q->queued=1;
    pthread_mutex_unlock(&q->lock);
    return 0;
}
/* Returns 0 idle, 1 saved, -1 error. Failed write remains pending unless
 * a newer confirmed configuration superseded it. Worker controls retry cadence. */
static int n47_save_queue_drain(N47SaveQueue *q,const char *dir)
{
    N47SportConfig c;
    int result;
    if(!q || pthread_mutex_lock(&q->lock)) return -1;
    if(!q->queued) { pthread_mutex_unlock(&q->lock); return 0; }
    c=q->pending; q->queued=0;
    pthread_mutex_unlock(&q->lock);
    result=n47_storage_save(dir,&c);
    if(result) {
        if(pthread_mutex_lock(&q->lock)) return -1;
        if(!q->queued) { q->pending=c; q->queued=1; }
        pthread_mutex_unlock(&q->lock);
        return -1;
    }
    return 1;
}
static void n47_save_queue_destroy(N47SaveQueue *q)
{
    if(q) pthread_mutex_destroy(&q->lock);
}
#endif
