#include <assert.h>
#include "../../examples/n47-sport/native_mailbox.h"
int main(void){
    N47NativeMailbox m;unsigned char p[N47_BRIDGE_SIZE];
    assert(!n47_native_supported(NULL));
    assert(!n47_mailbox_init(&m));
    assert(n47_mailbox_event(&m,CICFW_MOD_EV_VISIBILITY,1,NULL)==1);
    assert(n47_mailbox_pop(&m,p)==1 && p[1]==N47_BRIDGE_VISIBLE);
    assert(!pthread_mutex_lock(&m.lock));
    assert(n47_mailbox_event(&m,CICFW_MOD_EV_VISIBILITY,0,NULL)==-1 && m.failed);
    assert(!pthread_mutex_unlock(&m.lock));
    assert(!n47_mailbox_stop(&m));
    assert(n47_mailbox_pop(&m,p)==1 && p[1]==N47_BRIDGE_STOP);
    assert(n47_mailbox_event(&m,CICFW_MOD_EV_VISIBILITY,1,NULL)==-1);
    n47_mailbox_destroy(&m);return 0;
}
