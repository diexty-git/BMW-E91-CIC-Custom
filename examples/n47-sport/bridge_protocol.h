#ifndef N47_BRIDGE_PROTOCOL_H
#define N47_BRIDGE_PROTOCOL_H
#include "cicfw/module.h"
#include <string.h>
/* Fixed byte protocol; no borrowed pointers or native struct padding on wire.
 * Transport not implemented here. Visibility loss must stop renderer independently. */
#define N47_BRIDGE_SIZE 8u
#define N47_BRIDGE_KEY 1u
#define N47_BRIDGE_VISIBLE 2u
#define N47_BRIDGE_STOP 3u
static int n47_bridge_encode_key(const CicFwKeyEventV1 *k,unsigned char *p)
{
    if(!k || !p || k->struct_size<sizeof *k || k->pressed!=1 ||
       (k->key!=CICFW_KEY_BACK && (k->key<CICFW_KEY_PUSH || k->key>CICFW_KEY_CCW)) ||
       !k->steps || k->steps>65535u) return -1;
    if(k->key!=CICFW_KEY_CW && k->key!=CICFW_KEY_CCW && k->steps!=1) return -1;
    memset(p,0,N47_BRIDGE_SIZE);p[0]=1;p[1]=N47_BRIDGE_KEY;p[2]=(unsigned char)k->key;
    p[3]=(unsigned char)(k->steps>>8);p[4]=(unsigned char)k->steps;return 0;
}
static int n47_bridge_control(unsigned kind,unsigned visible,unsigned char *p)
{
    if(!p || (kind!=N47_BRIDGE_VISIBLE && kind!=N47_BRIDGE_STOP) ||
       visible>1 || (kind==N47_BRIDGE_STOP && visible)) return -1;
    memset(p,0,N47_BRIDGE_SIZE);p[0]=1;p[1]=(unsigned char)kind;p[2]=(unsigned char)visible;return 0;
}
static int n47_bridge_decode(const unsigned char *p,unsigned n,CicFwKeyEventV1 *k,unsigned *visible)
{
    CicFwKeyEventV1 tmp;unsigned char check[N47_BRIDGE_SIZE];
    if(!p || n!=N47_BRIDGE_SIZE || !k || !visible || p[0]!=1) return -1;
    if(p[1]==N47_BRIDGE_KEY) {
        tmp.struct_size=sizeof tmp;tmp.key=p[2];tmp.steps=((unsigned)p[3]<<8)|p[4];tmp.pressed=1;
        if(n47_bridge_encode_key(&tmp,check)||memcmp(p,check,n))return -1;
        *k=tmp;return N47_BRIDGE_KEY;
    }
    if(n47_bridge_control(p[1],p[2],check)||memcmp(p,check,n))return -1;
    *visible=p[2];return p[1];
}
#endif
