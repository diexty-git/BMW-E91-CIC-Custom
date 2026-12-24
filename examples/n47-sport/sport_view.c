/* Experimental renderer-only view. No transport, plugin registration,
 * display ownership or runtime integration. All calls on LVGL thread. */
#include "cicfw/ui.h"
#include "cicfw/n47_display.h"
#include <stdio.h>
#include <string.h>

typedef struct {
    CicFwUi *ui;
    lv_obj_t *power, *torque, *rpm, *boost;
} N47SportView;

int n47_sport_create(N47SportView *v,int width,int height)
{
    lv_obj_t *content;
    if(!v || width!=1280 || height!=480) return -1;
    memset(v,0,sizeof *v);
    v->ui=cicfw_ui_create(width,height,"Sport Displays");
    if(!v->ui) return -1;
    v->power=cicfw_ui_gauge(v->ui,"Estimated power (PS)",0,300);
    v->torque=cicfw_ui_gauge(v->ui,"Torque (Nm)",0,600);
    v->rpm=cicfw_ui_card(v->ui,"Engine speed","--","rpm",0);
    v->boost=cicfw_ui_card(v->ui,"Boost","--","bar",0);
    if(!v->power || !v->torque || !v->rpm || !v->boost) {
        cicfw_ui_destroy(v->ui);
        memset(v,0,sizeof *v);
        return -1;
    }
    content=cicfw_ui_content(v->ui);
    lv_obj_set_pos(content,12,65);
    lv_obj_set_size(content,width-24,370);
    lv_obj_set_layout(content,LV_LAYOUT_NONE);
    lv_obj_set_pos(v->power,8,8);
    lv_obj_set_pos(v->torque, 340,8);
    lv_obj_set_pos(v->rpm,width-310,8);
    lv_obj_set_pos(v->boost,width-310,150);
    return 0;
}
void n47_sport_update(N47SportView *v,const CicFwN47Display *d)
{
    char buf[32];
    int ok;
    if(!v || !v->ui || !d) return;
    ok=d->power_valid && d->ps>=0 && d->ps<=300;
    cicfw_ui_gauge_set(v->power,ok?(int)(d->ps+0.5):0,ok);
    ok=d->status[N47_TORQUE_NM]==N47_VALID &&
       d->value[N47_TORQUE_NM]>=0 && d->value[N47_TORQUE_NM]<=600;
    cicfw_ui_gauge_set(v->torque,ok?(int)(d->value[N47_TORQUE_NM]+0.5):0,ok);
    ok=d->status[N47_RPM]==N47_VALID && d->value[N47_RPM]>=0 &&
       d->value[N47_RPM]<=6500;
    if(ok) snprintf(buf,sizeof buf,"%.0f",d->value[N47_RPM]);
    cicfw_ui_card_set(v->rpm,ok?buf:"--","rpm",ok);
    ok=d->boost_valid && d->boost_bar>=-1.2 && d->boost_bar<=4.5;
    if(ok) snprintf(buf,sizeof buf,"%.2f",d->boost_bar);
    cicfw_ui_card_set(v->boost,ok?buf:"--","bar",ok);
}
void n47_sport_destroy(N47SportView *v)
{
    if(!v) return;
    if(v->ui) cicfw_ui_destroy(v->ui);
    memset(v,0,sizeof *v);
}
