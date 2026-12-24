#include <assert.h>
#include <stddef.h>
#include "../../examples/n47-sport/native_recover_run.h"
static int calls;
static int spawn_(void *ctx,const char *path,char *const argv[]){
    pid_t p;int status=*(int *)ctx;
    assert(!strcmp(path,"/test/n47-sport-recover") && !argv[1]);calls++;
    p=fork();if(!p)_exit(status);return (int)p;
}
int main(void){
    CicFwHostV1 h={0};N47BridgeChild c={0};pid_t pending=0;int status=0;
    h.struct_size=sizeof h;h.dir="/test";h.spawn_logged=spawn_;h.ctx=&status;
    c.fd=-1;c.status=7<<8;
    assert(!n47_recover_run(&h,&c,1,&pending) && !calls);
    c.reaped=1;
    assert(n47_recover_run(&h,&c,1,&pending)==1 && !pending && calls==1);
    status=1;
    assert(n47_recover_run(&h,&c,-1,&pending)==-1 && !pending && calls==2);
    return 0;
}
