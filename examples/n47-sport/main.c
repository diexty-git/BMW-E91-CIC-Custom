/* Timed renderer smoke executable. No physical input or ECU access yet. */
#include "sport_lifecycle.h"
#include <dlfcn.h>
#include <signal.h>
#include <time.h>
#include <unistd.h>
static volatile sig_atomic_t stopped;
static void stop_(int sig) { (void)sig; stopped=1; }
static unsigned disabled_identify(int (*cancel)(void *),void *ctx,CicFwDiagFrame *f)
{
    (void)cancel; (void)ctx; memset(f,0,sizeof *f); return N47_FAILED;
}
int main(int argc,char **argv)
{
    N47SportLifecycle app;
    void *lib;
    CicFwGfxQueryFn query;
    const CicFwGfxV1 *api;
    struct sigaction sa;
    struct timespec start,now;
    unsigned last=0,ms;
    int rc=0,r;
    if(argc!=2 || argv[1][0]!='/') {
        fprintf(stderr,"usage: n47-sport-smoke /absolute/config-directory\n"); return 2;
    }
    memset(&sa,0,sizeof sa); sa.sa_handler=stop_; sigemptyset(&sa.sa_mask);
    if(sigaction(SIGTERM,&sa,NULL)||sigaction(SIGINT,&sa,NULL)||sigaction(SIGHUP,&sa,NULL)) return 1;
    lib=dlopen(CICFW_GFX_LIBRARY,RTLD_NOW|RTLD_LOCAL);
    if(!lib) { fprintf(stderr,"GFX provider unavailable\n"); return 1; }
    query=(CicFwGfxQueryFn)dlsym(lib,CICFW_GFX_QUERY_SYMBOL);
    if(!query || !(api=query())) { dlclose(lib); return 1; }
    lv_init();
    if(clock_gettime(CLOCK_MONOTONIC,&start)||n47_lifecycle_open(&app,api,argv[1],disabled_identify)) {
        dlclose(lib); return 1;
    }
    while(!stopped) {
        if(clock_gettime(CLOCK_MONOTONIC,&now)) { rc=1; break; }
        ms=(unsigned)((now.tv_sec-start.tv_sec)*1000+(now.tv_nsec-start.tv_nsec)/1000000);
        if(ms>=15000u) break;
        if(n47_lifecycle_step(&app,ms-last)) { rc=1; break; }
        last=ms; usleep(20000);
    }
    do { r=n47_lifecycle_close(&app); if(r==1) usleep(1000); } while(r==1);
    if(r) rc=1;
    dlclose(lib); return rc;
}
