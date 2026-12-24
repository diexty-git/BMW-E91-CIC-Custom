#ifndef N47_SPORT_TELEMETRY_H
#define N47_SPORT_TELEMETRY_H
#include "cicfw/n47_display.h"
#include <pthread.h>
/* Single diagnostic producer; renderer copies values and computes freshness.
 * Stop and join producer before destroying mailbox. No I/O under lock. */
typedef struct { pthread_mutex_t lock; CicFwN47Values values; } N47Telemetry;
static int n47_telemetry_init(N47Telemetry *m)
{
    if(!m) return -1;
    memset(&m->values,0,sizeof m->values);
    return pthread_mutex_init(&m->lock,NULL);
}
static int n47_telemetry_publish(N47Telemetry *m,const CicFwN47Values *v)
{
    if(!m || !v || pthread_mutex_lock(&m->lock)) return -1;
    m->values=*v;
    pthread_mutex_unlock(&m->lock);
    return 0;
}
static int n47_telemetry_read(N47Telemetry *m,cicfw_u32 now,cicfw_u32 age,CicFwN47Display *out)
{
    CicFwN47Values copy;
    if(!out) return -1;
    cicfw_n47_display_capture(NULL,now,age,out);
    if(!m || pthread_mutex_lock(&m->lock)) return -1;
    copy=m->values;
    pthread_mutex_unlock(&m->lock);
    cicfw_n47_display_capture(&copy,now,age,out);
    return 0;
}
static void n47_telemetry_destroy(N47Telemetry *m)
{
    if(m) pthread_mutex_destroy(&m->lock);
}
#endif
