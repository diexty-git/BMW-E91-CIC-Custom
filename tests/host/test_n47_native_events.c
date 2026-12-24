#include <assert.h>
#include "../../examples/n47-sport/native_events.h"
static void noop(void *p){(void)p;}
static int spawn_(void *p,const char *s,char *const a[]){(void)p;(void)s;(void)a;return -1;}
int main(void){
    CicFwHostV1 h={0};N47BridgeQueue q;
    CicFwKeyEventV1 k={sizeof k,CICFW_KEY_PUSH,1,1};
    unsigned char p[N47_BRIDGE_SIZE];
    assert(!n47_native_supported(&h));
    h.abi_major=CICFW_MODULE_ABI_MAJOR;h.struct_size=sizeof h;
    h.capabilities=CICFW_HOST_CAP_KEY|CICFW_HOST_CAP_VISIBILITY;
    h.enter_fullscreen=noop;h.request_leave_fullscreen=noop;h.spawn_logged=spawn_;
    h.dir=h.data_dir=h.gfx_library="/test";
    assert(n47_native_supported(&h));
    h.capabilities=0;assert(!n47_native_supported(&h));
    n47_bridge_queue_init(&q);
    assert(n47_native_event(&q,CICFW_MOD_EV_KEY,k.key,&k)==0);
    assert(n47_native_event(&q,CICFW_MOD_EV_VISIBILITY,1,NULL)==1);
    assert(n47_native_event(&q,CICFW_MOD_EV_KEY,k.key,&k)==1);
    assert(n47_native_event(&q,CICFW_MOD_EV_VISIBILITY,0,NULL)==1);
    assert(n47_bridge_queue_pop(&q,p)==1 && p[1]==N47_BRIDGE_STOP);
    assert(n47_native_event(&q,CICFW_MOD_EV_VISIBILITY,1,NULL)==-1);
    return 0;
}
