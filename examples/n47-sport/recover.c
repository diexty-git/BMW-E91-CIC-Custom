/* Standalone recovery helper. Never load graphics provider in HmiMain. */
#include "cicfw/gfx.h"
#include <dlfcn.h>
#include <stdio.h>
#include <stddef.h>
static int restore_provider(const CicFwGfxV1 *api)
{
    if(!api || api->abi_major!=CICFW_GFX_ABI_MAJOR ||
       api->struct_size<CICFW_GFX_BASE_SIZE || !api->restore)return -1;
    return api->restore();
}
#ifndef N47_RECOVERY_TEST
int main(void)
{
    void *lib=dlopen(CICFW_GFX_LIBRARY,RTLD_NOW|RTLD_LOCAL);
    CicFwGfxQueryFn query;
    int r;
    if(!lib){fprintf(stderr,"Recovery provider unavailable\n");return 1;}
    query=(CicFwGfxQueryFn)dlsym(lib,CICFW_GFX_QUERY_SYMBOL);
    r=query?restore_provider(query()):-1;
    dlclose(lib);
    if(r){fprintf(stderr,"Recovery not confirmed; preserve lock and inspect\n");return 1;}
    puts("Provider reports recovery success");return 0;
}
#endif
