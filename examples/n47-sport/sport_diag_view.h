#ifndef N47_SPORT_DIAG_VIEW_H
#define N47_SPORT_DIAG_VIEW_H
#include "cicfw/ui.h"
#include "cicfw/n47_report.h"
#include "cicfw/n47_session.h"
typedef struct { lv_obj_t *root,*status,*report; } N47DiagView;
static int n47_diag_view_create(N47DiagView *v,lv_obj_t *parent)
{
    if(!v || !parent) return -1;
    memset(v,0,sizeof *v);
    v->root=lv_obj_create(parent);
    lv_obj_set_size(v->root,1000,400);
    lv_obj_center(v->root);
    lv_obj_set_style_bg_color(v->root,lv_color_hex(0x101010),0);
    v->status=lv_label_create(v->root);
    lv_obj_set_style_text_color(v->status,lv_color_hex(0xffffff),0);
    lv_label_set_text(v->status,"DDE: Ready");
    v->report=lv_label_create(v->root);
    lv_obj_set_pos(v->report,0,50);
    lv_obj_set_width(v->report,940);
    lv_label_set_long_mode(v->report,LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_color(v->report,lv_color_hex(0xff9500),0);
    lv_label_set_text(v->report,"");
    return 0;
}
static void n47_diag_view_update(N47DiagView *v,unsigned state,const CicFwDiagFrame *f)
{
    char report[CICFW_N47_REPORT_CAP];
    const char *status="DDE: Failed";
    if(!v || !v->root) return;
    report[0]=0;
    switch(state) {
    case N47_IDLE: status="DDE: Ready"; break;
    case N47_WAIT: status="DDE: Identifying"; break;
    case N47_DONE:
        if(!cicfw_n47_report(f,report,sizeof report)) status="DDE: Response received (unverified)";
        break;
    case N47_TIMEOUT: status="DDE: Timeout"; break;
    case N47_CANCELLED: status="DDE: Cancelled"; break;
    default: break;
    }
    lv_label_set_text(v->status,status);
    lv_label_set_text(v->report,report);
}
static void n47_diag_view_destroy(N47DiagView *v)
{
    if(!v) return;
    if(v->root) lv_obj_del(v->root);
    memset(v,0,sizeof *v);
}
#endif
