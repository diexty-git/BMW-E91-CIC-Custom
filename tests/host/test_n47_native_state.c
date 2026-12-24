#include <assert.h>
#include "../../examples/n47-sport/native_state.h"
int main(void){
    N47NativeState s={0};
    assert(!n47_state_start(&s));assert(n47_state_start(&s)==-1);
    assert(!n47_state_visible(&s));n47_state_stop(&s);
    assert(n47_state_visible(&s)==-1);assert(!n47_state_done(&s));
    assert(n47_state_start(&s)==-1);assert(!n47_state_retired(&s,1));
    assert(!n47_state_start(&s));n47_state_shutdown(&s);
    assert(!n47_state_done(&s));assert(!n47_state_retired(&s,1));
    assert(n47_state_start(&s)==-1);
    s.shutdown=0;assert(!n47_state_start(&s));assert(!n47_state_done(&s));
    assert(!n47_state_retired(&s,0));assert(n47_state_start(&s)==-1);
    return 0;
}
