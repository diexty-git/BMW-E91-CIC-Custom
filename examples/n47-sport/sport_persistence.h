#ifndef N47_SPORT_PERSISTENCE_H
#define N47_SPORT_PERSISTENCE_H
#include "sport_app.h"
#include "sport_save_queue.h"
/* Lifecycle owner loads before renderer creation; worker drains queue.
 * No disk access in renderer key handler. */
static int n47_persistence_load(const char *dir,N47SportConfig *cfg)
{
    if(!cfg) return -1;
    n47_config_defaults(cfg);
    return n47_storage_load(dir,cfg);
}
static int n47_persistence_key(N47SportApp *app,N47SaveQueue *queue,const CicFwKeyEventV1 *key)
{
    int result;
    if(!app || !queue) return -1;
    result=n47_app_key(app,key);
    if(result==N47_APP_SAVE && n47_save_queue_submit(queue,&app->config)) return -1;
    return result;
}
#endif
