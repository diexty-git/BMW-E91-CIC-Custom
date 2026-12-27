#ifndef N47_SPORT_LIFECYCLE_H
#define N47_SPORT_LIFECYCLE_H
#include "sport_display.h"
#include "sport_shell_persist.h"
typedef struct {
    N47SportDisplay display;
    N47SportShell shell;
    N47SaveService save;
    int live,stopping;
} N47SportLifecycle;
/* Process owner, LVGL initialized once. No automatic ECU requests. */
static int n47_lifecycle_open(N47SportLifecycle *a,const CicFwGfxV1 *api,const char *dir,N47IdentifyFn fn)
{
    N47SportConfig cfg;
    if(!a || !dir || !fn) return -1;
    memset(a,0,sizeof *a);
    n47_persistence_load(dir,&cfg);
    if(n47_save_service_start(&a->save,dir)) return -1;
    if(n47_display_open(&a->display,api)) { n47_save_service_stop(&a->save); return -1; }
    if(n47_shell_create(&a->shell,lv_disp_get_scr_act(a->display.display),&cfg,fn)) {
        n47_display_close(&a->display); n47_save_service_stop(&a->save); return -1;
    }
    a->live=1; return 0;
}
static int n47_lifecycle_key(N47SportLifecycle *a,const CicFwKeyEventV1 *key)
{
    int r;
    if(!a || !a->live || a->stopping) return -1;
    r=n47_shell_persist_key(&a->shell,&a->save,key);
    if(r==N47_APP_EXIT) a->stopping=1;
    return r;
}
static int n47_lifecycle_step(N47SportLifecycle *a,unsigned elapsed)
{
    if(!a || !a->live) return -1;
    if(n47_shell_refresh(&a->shell)<0) return -1;
    n47_panel_step(&a->shell.sport.panel,elapsed);
    return n47_display_step(&a->display,elapsed);
}
/* Returns 1 while diagnostic cancellation is pending; retry from owner loop.
 * Final close may wait for disk worker; no more UI events are accepted. */
static int n47_lifecycle_close(N47SportLifecycle *a)
{
    int gfx,save;
    if(!a || !a->live) return -1;
    a->stopping=1;
    if(a->shell.diag.active) {
        n47_diag_job_cancel(&a->shell.diag.job);
        if(n47_shell_refresh(&a->shell)<0) return -1;
        if(a->shell.diag.active) return 1;
    }
    if(n47_shell_destroy(&a->shell)) return -1;
    gfx=n47_display_close(&a->display);
    save=n47_save_service_stop(&a->save);
    a->live=0;
    return gfx || save?-1:0;
}
#endif
