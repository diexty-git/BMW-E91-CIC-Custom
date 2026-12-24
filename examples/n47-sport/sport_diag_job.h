#ifndef N47_SPORT_DIAG_JOB_H
#define N47_SPORT_DIAG_JOB_H
#include "cicfw/diag.h"
#include <string.h>
#include <pthread.h>
/* One identity attempt per job. Owner must ensure exclusive MOIP access.
 * Stable address; cancel and join before destroying. No LVGL calls. */
typedef unsigned (*N47IdentifyFn)(int (*)(void *),void *,CicFwDiagFrame *);
typedef struct {
    pthread_mutex_t lock;
    pthread_t thread;
    N47IdentifyFn identify;
    CicFwDiagFrame identity;
    unsigned state;
    int cancel;
} N47DiagJob;
static int n47_diag_cancelled(void *arg)
{
    N47DiagJob *j=arg;
    int c;
    pthread_mutex_lock(&j->lock); c=j->cancel; pthread_mutex_unlock(&j->lock);
    return c;
}
static void *n47_diag_job_main(void *arg)
{
    N47DiagJob *j=arg;
    j->state=j->identify(n47_diag_cancelled,j,&j->identity);
    return NULL;
}
static int n47_diag_job_start(N47DiagJob *j,N47IdentifyFn fn)
{
    if(!j || !fn) return -1;
    memset(j,0,sizeof *j); j->identify=fn;
    if(pthread_mutex_init(&j->lock,NULL)) return -1;
    if(pthread_create(&j->thread,NULL,n47_diag_job_main,j)) {
        pthread_mutex_destroy(&j->lock); return -1;
    }
    return 0;
}
static void n47_diag_job_cancel(N47DiagJob *j)
{
    pthread_mutex_lock(&j->lock); j->cancel=1; pthread_mutex_unlock(&j->lock);
}
static int n47_diag_job_join(N47DiagJob *j,unsigned *state,CicFwDiagFrame *identity)
{
    if(!j || pthread_join(j->thread,NULL)) return -1;
    if(state) *state=j->state;
    if(identity) *identity=j->identity;
    pthread_mutex_destroy(&j->lock);
    return 0;
}
#endif
