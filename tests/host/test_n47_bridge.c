#include <assert.h>
#include "../../examples/n47-sport/bridge_queue.h"
int main(void)
{
    CicFwKeyEventV1 k={sizeof k,CICFW_KEY_CW,65535,1},out;
    unsigned char p[N47_BRIDGE_SIZE];unsigned visible=0,i;
    assert(!n47_bridge_encode_key(&k,p));
    assert(n47_bridge_decode(p,sizeof p,&out,&visible)==N47_BRIDGE_KEY && out.steps==65535);
    for(i=5;i<8;i++){p[i]=1;assert(n47_bridge_decode(p,sizeof p,&out,&visible)==-1);p[i]=0;}
    assert(n47_bridge_decode(p,7,&out,&visible)==-1);
    k.pressed=0;assert(n47_bridge_encode_key(&k,p)==-1);
    k.pressed=1;k.key=99;assert(n47_bridge_encode_key(&k,p)==-1);
    k.key=CICFW_KEY_BACK;assert(n47_bridge_encode_key(&k,p)==-1);
    k.steps=1;assert(!n47_bridge_encode_key(&k,p));
    assert(n47_bridge_decode(p,sizeof p,&out,&visible)==N47_BRIDGE_KEY && out.key==CICFW_KEY_BACK);
    assert(!n47_bridge_control(N47_BRIDGE_VISIBLE,1,p));
    assert(n47_bridge_decode(p,sizeof p,&out,&visible)==N47_BRIDGE_VISIBLE && visible==1);
    assert(!n47_bridge_control(N47_BRIDGE_STOP,0,p));
    assert(n47_bridge_decode(p,sizeof p,&out,&visible)==N47_BRIDGE_STOP);
    {
        N47BridgeQueue q;
        unsigned char msg[N47_BRIDGE_SIZE];
        n47_bridge_queue_init(&q);
        assert(!n47_bridge_encode_key(&k,p));
        assert(n47_bridge_queue_push(&q,p)==0);
        assert(!n47_bridge_control(N47_BRIDGE_VISIBLE,1,msg));
        assert(n47_bridge_queue_push(&q,msg)==1);
        assert(n47_bridge_queue_pop(&q,msg)==1);
        assert(n47_bridge_queue_push(&q,p)==1);
        assert(!n47_bridge_control(N47_BRIDGE_VISIBLE,0,msg));
        assert(n47_bridge_queue_push(&q,msg)==1 && q.count==1);
        assert(n47_bridge_queue_pop(&q,msg)==1 && msg[1]==N47_BRIDGE_VISIBLE && msg[2]==0);
        assert(n47_bridge_queue_push(&q,p)==0);
        assert(!n47_bridge_control(N47_BRIDGE_VISIBLE,1,msg));
        assert(n47_bridge_queue_push(&q,msg)==1);
        assert(n47_bridge_queue_pop(&q,msg)==1);
        for(i=0;i<N47_BRIDGE_CAP;i++)assert(n47_bridge_queue_push(&q,p)==1);
        assert(n47_bridge_queue_push(&q,p)==-1 && q.stopped);
        assert(n47_bridge_queue_pop(&q,msg)==1 && msg[1]==N47_BRIDGE_STOP);
        assert(n47_bridge_queue_pop(&q,msg)==0);
        assert(n47_bridge_queue_push(&q,p)==-1);
    }
    return 0;
}
