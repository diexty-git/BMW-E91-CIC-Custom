#include <assert.h>
#define N47_RECOVERY_TEST
#include "../../examples/n47-sport/recover.c"
static int calls,result;
static int mock_restore(void){calls++;return result;}
int main(void)
{
    CicFwGfxV1 api={0};
    assert(restore_provider(NULL)==-1);
    api.abi_major=CICFW_GFX_ABI_MAJOR;api.struct_size=CICFW_GFX_BASE_SIZE;
    assert(restore_provider(&api)==-1 && calls==0);
    api.restore=mock_restore;api.struct_size=1;
    assert(restore_provider(&api)==-1 && calls==0);
    api.struct_size=CICFW_GFX_BASE_SIZE;result=-1;
    assert(restore_provider(&api)==-1 && calls==1);
    result=0;assert(restore_provider(&api)==0 && calls==2);
    return 0;
}
