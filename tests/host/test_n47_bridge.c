#include <assert.h>
#include "../../examples/n47-sport/bridge_protocol.h"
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
    return 0;
}
