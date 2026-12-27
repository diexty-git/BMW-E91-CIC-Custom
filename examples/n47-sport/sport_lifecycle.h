#ifndef N47_SPORT_LIFECYCLE_H
#define N47_SPORT_LIFECYCLE_H
#include "sport_display.h"
#include "sport_shell_persist.h"
#include "sport_refresh.h"
#include "sport_data_job.h"
typedef struct {
    N47SportDisplay display;
    N47SportShell shell;
    N47SaveService save;
    N47Telemetry telemetry;
    N47DataJob data;
    lv_obj_t *data_status;
    int live,stopping,data_active,data_stopping;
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
    if(n47_telemetry_init(&a->telemetry)){
        n47_shell_destroy(&a->shell);n47_display_close(&a->display);
        n47_save_service_stop(&a->save);return -1;
    }
    a->data_status=lv_label_create(a->shell.sport.panel.root);
    lv_label_set_text(a->data_status,"NO DATA SOURCE");
    lv_obj_set_style_text_color(a->data_status,lv_color_hex(0xffbd66),0);
    lv_obj_align(a->data_status,LV_ALIGN_TOP_RIGHT,-24,16);
    a->live=1; return 0;
}
/* Explicit source start only, after display open. No source is configured
 * by the target smoke executable. Source context remains owned by caller. */
static int n47_lifecycle_start_data(N47SportLifecycle *a,const N47DataOps *ops,void *ctx)
{
    if(!a || !a->live || a->stopping || a->data_active ||
       a->shell.diag.view.root || a->shell.sport.settings.active)return -1;
    if(n47_data_start(&a->data,&a->telemetry,ops,ctx))return -1;
    a->data_active=1;a->data_stopping=0;
    lv_label_set_text(a->data_status,"DATA SOURCE ACTIVE");return 0;
}
static void n47_lifecycle_cancel_data(N47SportLifecycle *a)
{
    if(a->data_active && !a->data_stopping){
        CicFwN47Display missing;
        a->data_stopping=1;n47_data_cancel(&a->data);
        lv_label_set_text(a->data_status,"DATA SOURCE STOPPING");
        cicfw_n47_display_capture(NULL,0,1500u,&missing);
        n47_panel_snapshot(&a->shell.sport.panel,&missing);
    }
}
static int n47_lifecycle_reap_data(N47SportLifecycle *a)
{
    int r;
    if(!a->data_active)return 0;
    r=n47_data_finish(&a->data);
    if(!r){
        a->data_active=a->data_stopping=0;
        lv_label_set_text(a->data_status,a->data.result?"DATA SOURCE UNAVAILABLE":"DATA SOURCE STOPPED");
    }
    return r;
}
static int n47_lifecycle_key(N47SportLifecycle *a,const CicFwKeyEventV1 *key)
{
    int r;
    if(!a || !a->live || a->stopping) return -1;
    if(key && key->struct_size>=sizeof *key && key->pressed &&
       key->key==CICFW_KEY_DOWN && !a->shell.sport.settings.active)
        n47_lifecycle_cancel_data(a);
    r=n47_shell_persist_key(&a->shell,&a->save,key);
    if(r==N47_APP_EXIT){a->stopping=1;n47_lifecycle_cancel_data(a);}
    return r;
}
static int n47_lifecycle_step(N47SportLifecycle *a,unsigned elapsed)
{
    cicfw_u32 now;
    if(!a || !a->live || n47_data_clock(&now)) return -1;
    if(n47_lifecycle_reap_data(a)<0) return -1;
    if(!a->data_stopping && n47_sport_refresh(&a->shell.sport,&a->telemetry,now)<0)return -1;
    if(n47_shell_refresh(&a->shell)<0) return -1;
    n47_panel_step(&a->shell.sport.panel,elapsed);
    return n47_display_step(&a->display,elapsed);
}
/* Returns 1 while diagnostic cancellation is pending; retry from owner loop.
 * Final close may wait for disk worker; no more UI events are accepted. */
static int n47_lifecycle_close(N47SportLifecycle *a)
{
    int gfx,save,r;
    if(!a || !a->live) return -1;
    a->stopping=1;
    n47_lifecycle_cancel_data(a);
    r=n47_lifecycle_reap_data(a);
    if(r)return r;
    if(a->shell.diag.active) {
        n47_diag_job_cancel(&a->shell.diag.job);
        if(n47_shell_refresh(&a->shell)<0) return -1;
        if(a->shell.diag.active) return 1;
    }
    if(n47_shell_destroy(&a->shell)) return -1;
    gfx=n47_display_close(&a->display);
    save=n47_save_service_stop(&a->save);
    n47_telemetry_destroy(&a->telemetry);
    a->live=0;
    return gfx || save?-1:0;
}
#endif
