#ifndef N47_NATIVE_EVENTS_H
#define N47_NATIVE_EVENTS_H
#include "bridge_queue.h"
#include <stddef.h>
/* HMI-thread event adapter only. No worker, launch or fullscreen acquisition. */
static int n47_native_supported(const CicFwHostV1 *h)
{
    return h && h->abi_major==CICFW_MODULE_ABI_MAJOR &&
        h->struct_size>=offsetof(CicFwHostV1,spawn_logged)+sizeof h->spawn_logged &&
        (h->capabilities&(CICFW_HOST_CAP_KEY|CICFW_HOST_CAP_VISIBILITY))==
        (CICFW_HOST_CAP_KEY|CICFW_HOST_CAP_VISIBILITY) &&
        h->enter_fullscreen && h->request_leave_fullscreen && h->spawn_logged &&
        h->dir && h->data_dir && h->gfx_library;
}
static int n47_native_event(N47BridgeQueue *q,uint32_t kind,uint32_t id,const void *parcel)
{
    unsigned char p[N47_BRIDGE_SIZE];
    const CicFwKeyEventV1 *k;
    if(!q)return -1;
    if(kind==CICFW_MOD_EV_VISIBILITY){
        if(parcel || id>1)return -1;
        /* Hide is terminal for this renderer session. */
        if(n47_bridge_control(id?N47_BRIDGE_VISIBLE:N47_BRIDGE_STOP,id,p))return -1;
    } else if(kind==CICFW_MOD_EV_KEY){
        k=(const CicFwKeyEventV1 *)parcel;
        if(!k || k->struct_size<sizeof *k || k->key!=id)return -1;
        if(!k->pressed)return 0;
        if(n47_bridge_encode_key(k,p))return -1;
    } else return 0;
    return n47_bridge_queue_push(q,p);
}
#endif
