#ifndef N47_SPORT_DATA_JOB_H
#define N47_SPORT_DATA_JOB_H
#include "sport_diag_job.h"
#include "sport_telemetry.h"
#include <time.h>
#include <unistd.h>

/* Internal decoded-data source contract. Implementations must be bounded,
 * check cancellation, use the monotonic clock below for sample timestamps,
 * and perform at most one request per sample call. No implementation here
 * is authorized to send a request to an unidentified DDE. */
typedef struct {
    int (*open)(void *,int (*)(void *),void *,cicfw_u32);
    int (*sample)(void *,int (*)(void *),void *,cicfw_u32,CicFwN47Values *);
    void (*close)(void *);
} N47DataOps;
typedef struct {
    pthread_mutex_t lock;pthread_t thread;
    N47DataOps ops;void *ctx;N47Telemetry *mailbox;
    int cancel,finished,result;
} N47DataJob;

static int n47_data_clock(cicfw_u32 *now)
{
    struct timespec t;
    if(clock_gettime(CLOCK_MONOTONIC,&t))return -1;
    *now=(cicfw_u32)t.tv_sec*1000u+(cicfw_u32)t.tv_nsec/1000000u;
    return 0;
}
static int n47_data_cancelled(void *ctx)
{
    N47DataJob *j=ctx;int cancel;
    pthread_mutex_lock(&j->lock);cancel=j->cancel;pthread_mutex_unlock(&j->lock);
    return cancel;
}
static void n47_data_cancel(N47DataJob *j)
{
    pthread_mutex_lock(&j->lock);j->cancel=1;pthread_mutex_unlock(&j->lock);
}
static void *n47_data_main(void *ctx)
{
    N47DataJob *j=ctx;
    CicFwN47Values v;
    cicfw_u32 start,now;
    int opened=0,result=-1;
    if(!n47_data_cancelled(j) && !n47_data_clock(&start) &&
       !j->ops.open(j->ctx,n47_data_cancelled,j,start+3000u)){
        opened=1;
        if(n47_data_clock(&now) || (cicfw_u32)(now-start)>=3000u)goto done;
        while(!n47_data_cancelled(j)){
            if(n47_data_clock(&start))break;
            memset(&v,0,sizeof v);
            if(j->ops.sample(j->ctx,n47_data_cancelled,j,start+1000u,&v)!=1)
                break;
            if(n47_data_cancelled(j) || n47_data_clock(&now) ||
               (cicfw_u32)(now-start)>=1000u)break;
            if(n47_telemetry_publish(j->mailbox,&v))break;
            /* No overlapping sample calls or catch-up bursts after a slow read. */
            while(!n47_data_cancelled(j)){
                if(n47_data_clock(&now))goto done;
                if((cicfw_u32)(now-start)>=1000u)break;
                usleep(20000);
            }
        }
    }
done:
    /* Clear data before closing transport; stop on first failure. */
    memset(&v,0,sizeof v);n47_telemetry_publish(j->mailbox,&v);
    if(opened)j->ops.close(j->ctx);
    if(n47_data_cancelled(j))result=0;
    pthread_mutex_lock(&j->lock);j->finished=1;j->result=result;pthread_mutex_unlock(&j->lock);
    return NULL;
}
/* Renderer owner acquires and releases the same gate as identity jobs. */
static int n47_data_start(N47DataJob *j,N47Telemetry *m,const N47DataOps *ops,void *ctx)
{
    CicFwN47Values v;
    if(!j || !m || !ops || !ops->open || !ops->sample || !ops->close ||
       pthread_mutex_trylock(&n47_diag_gate))return -1;
    memset(j,0,sizeof *j);j->ops=*ops;j->ctx=ctx;j->mailbox=m;
    memset(&v,0,sizeof v);
    if(n47_telemetry_publish(m,&v) || pthread_mutex_init(&j->lock,NULL)){
        pthread_mutex_unlock(&n47_diag_gate);return -1;
    }
    if(pthread_create(&j->thread,NULL,n47_data_main,j)){
        pthread_mutex_destroy(&j->lock);pthread_mutex_unlock(&n47_diag_gate);return -1;
    }
    return 0;
}
/* Renderer owner. Returns 1 pending, 0 joined, -1 join error.
 * Join is permitted only after the worker signals completion. */
static int n47_data_finish(N47DataJob *j)
{
    int finished;
    pthread_mutex_lock(&j->lock);finished=j->finished;pthread_mutex_unlock(&j->lock);
    if(!finished)return 1;
    if(pthread_join(j->thread,NULL))return -1;
    pthread_mutex_destroy(&j->lock);pthread_mutex_unlock(&n47_diag_gate);
    return 0;
}
#endif
