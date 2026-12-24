#ifndef N47_SPORT_SAVE_WORKER_H
#define N47_SPORT_SAVE_WORKER_H
#include "sport_storage.h"
#include <pthread.h>
/* One-shot worker. Owner joins off renderer thread before reuse/destruction.
 * Configuration and directory are copied before starting. */
typedef struct {
    pthread_t thread;
    N47SportConfig config;
    char dir[512];
    int running,result;
} N47SaveWorker;
static void *n47_save_worker_main(void *arg)
{
    N47SaveWorker *w=arg;
    w->result=n47_storage_save(w->dir,&w->config);
    return NULL;
}
static int n47_save_worker_start(N47SaveWorker *w,const char *dir,const N47SportConfig *cfg)
{
    if(!w || w->running || !dir || dir[0]!='/' || strlen(dir)>=sizeof w->dir || !n47_config_valid(cfg)) return -1;
    strcpy(w->dir,dir); w->config=*cfg; w->result=-1;
    if(pthread_create(&w->thread,NULL,n47_save_worker_main,w)) return -1;
    w->running=1; return 0;
}
static int n47_save_worker_join(N47SaveWorker *w)
{
    if(!w || !w->running || pthread_join(w->thread,NULL)) return -1;
    w->running=0; return w->result;
}
#endif
