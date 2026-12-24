#ifndef N47_SPORT_SETTINGS_VIEW_H
#define N47_SPORT_SETTINGS_VIEW_H
#include "sport_settings.h"
typedef struct { lv_obj_t *root,*rows[4]; } N47SettingsView;
static void n47_settings_view_update(N47SettingsView *v,const N47SportSettings *s)
{
    static const char *names[]={"Classic E-Series","M Sport Red","Digital Blue","Night Amber","M Light Blue","M Dark Blue","Alpine White"};
    unsigned i;
    if(!v || !v->root || !s || !n47_config_valid(&s->draft)) return;
    lv_label_set_text_fmt(v->rows[0],"Color scheme: %s",names[s->draft.theme]);
    lv_label_set_text_fmt(v->rows[1],"Start page: %s",s->draft.page?"Extended Sport":"Classic Sport");
    lv_label_set_text_fmt(v->rows[2],"Power scale: %u PS",s->draft.power);
    lv_label_set_text_fmt(v->rows[3],"Torque scale: %u Nm",s->draft.torque);
    for(i=0;i<4;i++) lv_obj_set_style_text_color(v->rows[i],lv_color_hex(i==s->field?0xff7800:0xffffff),0);
}
static int n47_settings_view_create(N47SettingsView *v,lv_obj_t *parent,const N47SportSettings *s)
{
    unsigned i;
    lv_obj_t *label;
    if(!v || !parent || !s || !s->active || !n47_config_valid(&s->draft)) return -1;
    memset(v,0,sizeof *v);
    v->root=lv_obj_create(parent);
    lv_obj_set_size(v->root,800,400);
    lv_obj_center(v->root);
    lv_obj_clear_flag(v->root,LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(v->root,lv_color_hex(0x151515),0);
    label=lv_label_create(v->root);
    lv_label_set_text(label,"Sport Displays - Settings");
    lv_obj_set_style_text_color(label,lv_color_hex(0xffffff),0);
    lv_obj_set_pos(label,24,16);
    for(i=0;i<4;i++) {
        v->rows[i]=lv_label_create(v->root);
        lv_obj_set_pos(v->rows[i],24,76+i*60);
    }
    n47_settings_view_update(v,s);
    return 0;
}
static void n47_settings_view_destroy(N47SettingsView *v)
{
    if(v && v->root) { lv_obj_del(v->root); memset(v,0,sizeof *v); }
}
#endif
