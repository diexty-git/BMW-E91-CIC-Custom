#ifndef N47_SPORT_PANEL_H
#define N47_SPORT_PANEL_H
#include "sport_dial.h"
#include "sport_style.h"
#include <string.h>
typedef struct { lv_obj_t *root; N47SportDial power,torque; } N47SportPanel;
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
    lv_obj_align(label,LV_ALIGN_BOTTOM_LEFT,270,-20);
    label=lv_label_create(p->root);
    lv_label_set_text(label,"Torque (Nm)");
    lv_obj_set_style_text_color(label,lv_color_hex(0xffffff),0);
    lv_obj_align(label,LV_ALIGN_BOTTOM_LEFT,910,-20);
    return n47_panel_theme(p,theme);
}
static void n47_panel_update(N47SportPanel *p,int power,int power_valid,int torque,int torque_valid)
{
    if(!p || !p->root) return;
    n47_dial_update(&p->power,power,power_valid);
    n47_dial_update(&p->torque,torque,torque_valid);
}
#endif
