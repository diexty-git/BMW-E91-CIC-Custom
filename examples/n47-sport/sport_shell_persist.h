#ifndef N47_SPORT_SHELL_PERSIST_H
#define N47_SPORT_SHELL_PERSIST_H
#include "sport_shell.h"
#include "sport_save_service.h"
/* Renderer only; service already started by lifecycle owner. */
static int n47_shell_persist_key(N47SportShell *shell,N47SaveService *service,const CicFwKeyEventV1 *key)
{
    int r;
    if(!shell || !service) return -1;
    r=n47_shell_key(shell,key);
    if(r==N47_APP_SAVE && n47_save_service_submit(service,&shell->sport.config)) return -1;
    return r;
}
#endif
