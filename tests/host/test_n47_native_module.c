#include <assert.h>
#include "../../examples/n47-sport/native_module.c"
static int messages,restarts;
static void restart_(void *p){(void)p;restarts++;}
static void msg(void *p,const char *s){(void)p;assert(strstr(s,"disabled"));messages++;}
static int spawn_(void *p,const char *s,char *const a[],int fd)
{(void)p;(void)s;(void)a;(void)fd;assert(0);return -1;}
int main(void){
    CicFwHostV1 h={0};void *self=NULL;char rows[1][CICFW_ROW_MAX];
    const CicFwModuleV1 *m=cicfw_module_query();
    assert(m->init(&h,&self)<0);
    h.abi_major=CICFW_MODULE_ABI_MAJOR;h.struct_size=sizeof h;
    h.spawn_logged_ipc=spawn_;h.set_message=msg;
    assert(m->init(&h,&self)<0);
    h.require_restart_after_shutdown=restart_;
    assert(!m->init(&h,&self));assert(restarts==1);assert(m->rows(self,rows,1)==1);
    assert(strstr(rows[0],"Sport Displays"));
    assert(m->select(self,0)==CICFW_SEL_STAY && messages==1);
    m->shutdown(self);return 0;
}
