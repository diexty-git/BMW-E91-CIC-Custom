/* Experimental menu descriptor only: deliberately no fullscreen or spawn.
 * Enable launch only after HMI-safe lifecycle and target validation. */
#include <cicfw/module.h>
#include <stddef.h>
#include <string.h>
static int init_(const CicFwHostV1 *h,void **self)
{
    if(!h || !self || h->abi_major!=CICFW_MODULE_ABI_MAJOR ||
       h->struct_size<offsetof(CicFwHostV1,require_restart_after_shutdown)+sizeof h->require_restart_after_shutdown ||
       !h->spawn_logged_ipc || !h->set_message || !h->require_restart_after_shutdown)return -1;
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
    if(h && row==0)h->set_message(h->ctx,"Renderer launch disabled pending validation");
    return CICFW_SEL_STAY;
}
static const CicFwModuleV1 descriptor={
    CICFW_MODULE_ABI_MAJOR,sizeof(CicFwModuleV1),init_,shutdown_,rows_,select_,NULL
};
const CicFwModuleV1 *cicfw_module_query(void){return &descriptor;}
