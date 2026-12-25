/* Linux bench exercises the worker. Target builds remain menu-only. */
#include <cicfw/module.h>
#include <stddef.h>
#include <string.h>
#if defined(N47_HOST_BENCH) && defined(__linux__)
#include "native_control.h"
static N47NativeControl control;
static pthread_mutex_t completion=PTHREAD_MUTEX_INITIALIZER;
static int started,joining,joined;
static void *reap_(void *unused)
{
    int result=n47_control_join(&control);
    (void)unused;
    pthread_mutex_lock(&completion);
    joined=(result==0 || result==N47_SESSION_NOT_STARTED)?1:-1;
    pthread_mutex_unlock(&completion);
    return NULL;
}
static int stop_(void *self)
{
    pthread_t thread;
    int result;
    (void)self;
    if(!started)return 1;
    if(!joining){
        n47_control_cancel(&control);
        if(n47_control_revoke_leave(&control))return 0;
        if(pthread_create(&thread,NULL,reap_,NULL))return 0;
        joining=1;
        pthread_detach(thread);
    }
    if(pthread_mutex_trylock(&completion))return 0;
    result=joined;
    pthread_mutex_unlock(&completion);
    return result;
}
static int32_t event_(void *self,uint32_t kind,uint32_t id,const void *parcel)
{
    (void)self;
    if(started && kind==CICFW_MOD_EV_VISIBILITY && !id && !parcel){
        stop_(self);
        return 1;
    }
    return started && !joining && n47_control_event(&control,kind,id,parcel)>0;
}
#else
#define event_ NULL
#endif
static int init_(const CicFwHostV1 *h,void **self)
{
    if(!h || !self || h->abi_major!=CICFW_MODULE_ABI_MAJOR ||
       h->struct_size<offsetof(CicFwHostV1,require_restart_after_shutdown)+sizeof h->require_restart_after_shutdown ||
       !h->spawn_logged_ipc || !h->set_message || !h->require_restart_after_shutdown)return -1;
#if defined(N47_HOST_BENCH) && defined(__linux__)
    if(started || h->struct_size<sizeof *h || !h->clear_pending_leave || !h->set_shutdown_poll || !n47_native_supported(h))return -1;
    h->set_shutdown_poll(h->ctx,stop_);
#endif
    h->require_restart_after_shutdown(h->ctx);
    *self=(void *)h;return 0;
}
static void shutdown_(void *self){(void)self;}
static int rows_(void *self,char rows[][CICFW_ROW_MAX],int max)
{
    if(!self || !rows || max<1)return 0;
    strcpy(rows[0],"Sport Displays - experimental");return 1;
}
static int select_(void *self,int row)
{
    const CicFwHostV1 *h=self;
#if defined(N47_HOST_BENCH) && defined(__linux__)
    if(h && row==0){
        if(started){
            int status;
            if(!joining && !n47_control_status(&control,&status))return CICFW_SEL_STAY;
            status=stop_(self);
            if(status!=1){
                h->set_message(h->ctx,status<0?"Worker failed, restart required":"Worker stopping, retry");
                return CICFW_SEL_STAY;
            }
            started=joining=joined=0;
            h->clear_pending_leave(h->ctx);
        }
        if(n47_control_start(&control,h))h->set_message(h->ctx,"Worker start failed");
        else {started=1;h->enter_fullscreen(h->ctx);}
    }
#else
    if(h && row==0)h->set_message(h->ctx,"Renderer launch disabled pending validation");
#endif
    return CICFW_SEL_STAY;
}
static const CicFwModuleV1 descriptor={
    CICFW_MODULE_ABI_MAJOR,sizeof(CicFwModuleV1),init_,shutdown_,rows_,select_,event_
};
const CicFwModuleV1 *cicfw_module_query(void){return &descriptor;}
