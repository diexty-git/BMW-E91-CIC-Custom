/* Timed renderer smoke executable. Optional inherited IPC input; no ECU access. */
#include "sport_lifecycle.h"
#include "bridge_ipc.h"
#include <limits.h>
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
    int rc=0,r,fd=-1,visible=0;
    unsigned char packet[N47_BRIDGE_SIZE];
    CicFwKeyEventV1 key;
    unsigned v,i;
    char *end;
    long parsed;
    if((argc!=2 && argc!=3) || argv[1][0]!='/') {
        fprintf(stderr,"usage: n47-sport-smoke /absolute/config-directory [inherited-ipc-fd]\n"); return 2;
    }
    if(argc==3) {
        int type,flags;
        socklen_t len=sizeof type;
        errno=0;parsed=strtol(argv[2],&end,10);
        if(errno || end==argv[2] || *end || parsed<3 || parsed>INT_MAX)return 2;
        fd=(int)parsed;
        flags=fcntl(fd,F_GETFL,0);
        if(flags<0 || !(flags&O_NONBLOCK) ||
           getsockopt(fd,SOL_SOCKET,SO_TYPE,&type,&len) || type!=SOCK_DGRAM)return 2;
        /* Require explicit visible message before acquiring graphics. */
        for(i=0;i<100 && !visible;i++){
            r=n47_ipc_receive(fd,packet);
            if(r<0)return 1;
            if(r==1){
                r=n47_bridge_decode(packet,sizeof packet,&key,&v);
                if(r!=N47_BRIDGE_VISIBLE || !v)return 1;
                visible=1;
            } else usleep(10000);
        }
        if(!visible)return 1;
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
        if(fd>=0) {
            for(i=0;i<16;i++){
                r=n47_ipc_receive(fd,packet);
                if(!r)break;
                if(r<0){rc=1;stopped=1;break;}
                r=n47_bridge_decode(packet,sizeof packet,&key,&v);
                if(r==N47_BRIDGE_STOP || (r==N47_BRIDGE_VISIBLE && !v)){stopped=1;break;}
                if(r==N47_BRIDGE_KEY){
                    r=n47_lifecycle_key(&app,&key);
                    if(r<0){rc=1;stopped=1;break;}
                    if(app.stopping){stopped=1;break;}
                }
            }
            if(stopped)break;
        }
        if(n47_lifecycle_step(&app,ms-last)) { rc=1; break; }
        last=ms; usleep(20000);
    }
    do { r=n47_lifecycle_close(&app); if(r==1) usleep(1000); } while(r==1);
    if(r) rc=1;
    dlclose(lib); if(fd>=0)close(fd); return rc;
}
