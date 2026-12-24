/* Experimental renderer-only view. No transport, plugin registration,
 * display ownership or runtime integration. All calls on LVGL thread. */
#include "cicfw/ui.h"
#include "sport_style.h"
#include "cicfw/n47_display.h"
#include <stdio.h>
#include <string.h>

typedef struct {
    CicFwUi *ui;
    lv_obj_t *power, *torque, *rpm, *boost;
} N47SportView;

int n47_sport_create(N47SportView *v,int width,int height)
{
    if(!v || width!=1280 || height!=480) return -1;
    memset(v,0,sizeof *v);
    v->ui=cicfw_ui_create(width,height,"Sport Displays");
    if(!v->ui) return -1;
    n47_sport_create_tiles(v->ui,&v->power,&v->torque,&v->rpm,&v->boost);
    if(!v->power || !v->torque || !v->rpm || !v->boost) {
        cicfw_ui_destroy(v->ui);
        memset(v,0,sizeof *v);
        return -1;
    }
    n47_sport_layout(v->ui,v->power,v->torque,v->rpm,v->boost,width);
    return 0;
}
/* Explicit opt-in; original SDK appearance remains the default. */
int n47_sport_set_theme(N47SportView *v,unsigned theme)
{
    const N47SportPalette *p;
    if(!v || !v->ui || theme>=N47_THEME_COUNT) return -1;
    p=&n47_palettes[theme];
    lv_obj_set_style_bg_color(cicfw_ui_screen(v->ui),lv_color_hex(p->background),0);
    lv_obj_set_style_bg_color(cicfw_ui_content(v->ui),lv_color_hex(p->background),0);
    n47_sport_color_tile(v->power,p);
    n47_sport_color_tile(v->torque,p);
    n47_sport_color_tile(v->rpm,p);
    n47_sport_color_tile(v->boost,p);
    return 0;
}
void n47_sport_update(N47SportView *v,const CicFwN47Display *d)
{
    char buf[32];
    int ok;
    if(!v || !v->ui || !d) return;
    ok=d->power_valid && d->ps>=0 && d->ps<=N47_SPORT_POWER_MAX;
    cicfw_ui_gauge_set(v->power,ok?(int)(d->ps+0.5):0,ok);
    ok=d->status[N47_TORQUE_NM]==N47_VALID &&
       d->value[N47_TORQUE_NM]>=0 && d->value[N47_TORQUE_NM]<=N47_SPORT_TORQUE_MAX;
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
