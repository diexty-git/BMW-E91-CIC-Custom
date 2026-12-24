#ifndef N47_SPORT_PANEL_H
#define N47_SPORT_PANEL_H
#include "sport_dial.h"
#include "sport_style.h"
#include "cicfw/n47_display.h"
#include <string.h>
#include <stdio.h>
typedef struct { lv_obj_t *root,*power_text,*torque_text,*metrics[6]; N47SportDial power,torque; } N47SportPanel;
/* Caller must keep panel at a stable address until destroy. LVGL thread only. */
static int n47_panel_theme(N47SportPanel *p,unsigned theme)
{
    if(!p || !p->root || theme>=N47_THEME_COUNT) return -1;
    lv_obj_set_style_bg_color(p->root,lv_color_hex(n47_palettes[theme].background),0);
    n47_dial_color(&p->power,n47_palettes[theme].accent);
    n47_dial_color(&p->torque,n47_palettes[theme].accent);
    return 0;
}
static void n47_panel_destroy(N47SportPanel *p)
{
    if(!p) return;
    if(p->root) lv_obj_del(p->root);
    memset(p,0,sizeof *p);
}
static int n47_panel_create(N47SportPanel *p,lv_obj_t *parent,unsigned theme)
{
    lv_obj_t *label;
    unsigned i;
    static const char *names[]={"Boost","Rail","Oil","Coolant","Intake air","Engine speed"};
    if(!p || !parent || theme>=N47_THEME_COUNT) return -1;
    memset(p,0,sizeof *p);
    p->root=lv_obj_create(parent);
    lv_obj_set_size(p->root,1280,480);
    lv_obj_set_pos(p->root,0,0);
    lv_obj_set_style_pad_all(p->root,0,0);
    lv_obj_set_style_border_width(p->root,0,0);
    lv_obj_clear_flag(p->root,LV_OBJ_FLAG_SCROLLABLE);
    if(n47_dial_create(&p->power,p->root,360,200,n47_palettes[theme].accent) ||
       n47_dial_create(&p->torque,p->root,360,400,n47_palettes[theme].accent)) {
        n47_panel_destroy(p); return -1;
    }
    lv_obj_set_pos(p->power.meter,140,45);
    lv_obj_set_pos(p->torque.meter,780,45);
    n47_dial_triangle(&p->power,1);
    n47_dial_triangle(&p->torque,1);
    label=lv_label_create(p->root);
    lv_label_set_text(label,"Sport Displays");
    lv_obj_set_style_text_color(label,lv_color_hex(0xffffff),0);
    lv_obj_set_pos(label,24,12);
    label=lv_label_create(p->root);
    lv_label_set_text(label,"Power (PS)");
    lv_obj_set_style_text_color(label,lv_color_hex(0xffffff),0);
    lv_obj_align(label,LV_ALIGN_BOTTOM_LEFT,270,-72);
    label=lv_label_create(p->root);
    lv_label_set_text(label,"Torque (Nm)");
    lv_obj_set_style_text_color(label,lv_color_hex(0xffffff),0);
    lv_obj_align(label,LV_ALIGN_BOTTOM_LEFT,910,-72);
    p->power_text=lv_label_create(p->root);
    p->torque_text=lv_label_create(p->root);
    lv_label_set_text(p->power_text,"-- PS");
    lv_label_set_text(p->torque_text,"-- Nm");
    lv_obj_set_style_text_color(p->power_text,lv_color_hex(0xffffff),0);
    lv_obj_set_style_text_color(p->torque_text,lv_color_hex(0xffffff),0);
    lv_obj_set_pos(p->power_text,290,245);
    lv_obj_set_pos(p->torque_text,930,245);
    for(i=0;i<6;i++) {
        p->metrics[i]=lv_label_create(p->root);
        lv_label_set_text_fmt(p->metrics[i],"%s: --",names[i]);
        lv_obj_set_style_text_color(p->metrics[i],lv_color_hex(0xffffff),0);
        lv_obj_set_pos(p->metrics[i],20+i*210,450);
    }
    return n47_panel_theme(p,theme);
}
static void n47_panel_update(N47SportPanel *p,int power,int power_valid,int torque,int torque_valid)
{
    if(!p || !p->root) return;
    n47_dial_update(&p->power,power,power_valid);
    n47_dial_update(&p->torque,torque,torque_valid);
    if(power_valid) lv_label_set_text_fmt(p->power_text,"%d PS",power);
    else lv_label_set_text(p->power_text,"-- PS");
    if(torque_valid) lv_label_set_text_fmt(p->torque_text,"%d Nm",torque);
    else lv_label_set_text(p->torque_text,"-- Nm");
}
static void n47_panel_metric(lv_obj_t *label,const char *name,const char *unit,
                             double value,int valid,double low,double high,int decimals)
{
    char text[64];
    if(!valid || !(value>=low && value<=high))
        snprintf(text,sizeof text,"%s: --",name);
    else
        snprintf(text,sizeof text,"%s: %.*f %s",name,decimals,value,unit);
    if(strcmp(lv_label_get_text(label),text)) lv_label_set_text(label,text);
}
static void n47_panel_snapshot(N47SportPanel *p,const CicFwN47Display *d)
{
    int pv,tv;
    if(!p || !p->root || !d) return;
    pv=d->power_valid && d->ps>=0 && d->ps<=1000;
    tv=d->status[N47_TORQUE_NM]==N47_VALID &&
       d->value[N47_TORQUE_NM]>=0 && d->value[N47_TORQUE_NM]<=1000;
    n47_panel_update(p,pv?(int)(d->ps+0.5):0,pv,
                     tv?(int)(d->value[N47_TORQUE_NM]+0.5):0,tv);
    n47_panel_metric(p->metrics[0],"Boost","bar",d->boost_bar,d->boost_valid,-2,5,2);
    n47_panel_metric(p->metrics[2],"Oil","C",d->value[N47_OIL_C],d->status[N47_OIL_C]==N47_VALID,-50,180,0);
    n47_panel_metric(p->metrics[3],"Coolant","C",d->value[N47_COOLANT_C],d->status[N47_COOLANT_C]==N47_VALID,-50,150,0);
    n47_panel_metric(p->metrics[4],"Intake air","C",d->value[N47_INTAKE_C],d->status[N47_INTAKE_C]==N47_VALID,-50,150,0);
    n47_panel_metric(p->metrics[5],"Engine speed","rpm",d->value[N47_RPM],d->status[N47_RPM]==N47_VALID,0,6500,0);
}
#endif
