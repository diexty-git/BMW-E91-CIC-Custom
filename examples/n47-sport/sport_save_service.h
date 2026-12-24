#ifndef N47_SPORT_SAVE_SERVICE_H
#define N47_SPORT_SAVE_SERVICE_H
#include "sport_persistence.h"
/* Stable address. Stop/join outside renderer thread after producer stops. */
typedef struct {
    N47SaveQueue queue;
    pthread_mutex_t lock;
    pthread_cond_t wake;
    pthread_t thread;
    char dir[512];
    int pending,stop,result;
} N47SaveService;
static void *n47_save_service_main(void *arg)
{
    N47SaveService *s=arg;
    pthread_mutex_lock(&s->lock);
    for(;;) {
        while(!s->pending && !s->stop) pthread_cond_wait(&s->wake,&s->lock);
        if(!s->pending && s->stop) break;
        s->pending=0;
        pthread_mutex_unlock(&s->lock);
        s->result=n47_save_queue_drain(&s->queue,s->dir);
        pthread_mutex_lock(&s->lock);
    }
    pthread_mutex_unlock(&s->lock);
    return NULL;
}
static int n47_save_service_start(N47SaveService *s,const char *dir)
{
    if(!s || !dir || dir[0]!='/' || strlen(dir)>=sizeof s->dir) return -1;
    memset(s,0,sizeof *s); strcpy(s->dir,dir);
    if(n47_save_queue_init(&s->queue)) return -1;
    if(pthread_mutex_init(&s->lock,NULL)) { n47_save_queue_destroy(&s->queue); return -1; }
    if(pthread_cond_init(&s->wake,NULL)) { pthread_mutex_destroy(&s->lock); n47_save_queue_destroy(&s->queue); return -1; }
    if(pthread_create(&s->thread,NULL,n47_save_service_main,s)) {
        pthread_cond_destroy(&s->wake); pthread_mutex_destroy(&s->lock); n47_save_queue_destroy(&s->queue); return -1;
    }
    return 0;
}
static int n47_save_service_submit(N47SaveService *s,const N47SportConfig *cfg)
{
    if(!s || n47_save_queue_submit(&s->queue,cfg)) return -1;
    pthread_mutex_lock(&s->lock); s->pending=1;
    pthread_cond_signal(&s->wake); pthread_mutex_unlock(&s->lock);
    return 0;
}
static int n47_save_service_key(N47SaveService *s,N47SportApp *app,const CicFwKeyEventV1 *key)
{
    int r;
    if(!s) return -1;
    r=n47_persistence_key(app,&s->queue,key);
    if(r==N47_APP_SAVE) {
        pthread_mutex_lock(&s->lock); s->pending=1;
        pthread_cond_signal(&s->wake); pthread_mutex_unlock(&s->lock);
    }
    return r;
}
static int n47_save_service_stop(N47SaveService *s)
{
    int r;
    if(!s) return -1;
    pthread_mutex_lock(&s->lock); s->stop=1; s->pending=1;
    pthread_cond_signal(&s->wake); pthread_mutex_unlock(&s->lock);
    if(pthread_join(s->thread,NULL)) return -1;
    r=s->result;
    pthread_cond_destroy(&s->wake); pthread_mutex_destroy(&s->lock);
    n47_save_queue_destroy(&s->queue);
    return r<0?-1:0;
}
#endif
