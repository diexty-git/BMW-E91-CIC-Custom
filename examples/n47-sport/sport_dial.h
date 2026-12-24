#ifndef N47_SPORT_DIAL_H
#define N47_SPORT_DIAL_H
#include "cicfw/ui.h"
typedef struct { lv_obj_t *meter; lv_meter_indicator_t *needle, *arc, *shade, *rim; lv_meter_scale_t *scale; int maximum; } N47SportDial;
static unsigned long n47_dial_dim(unsigned long rgb)
{
    return ((rgb & 0xfcfcfcUL)>>2);
}
/* Experimental standalone dial; parent owns the LVGL object. */
static int n47_dial_create(N47SportDial *d,lv_obj_t *parent,int size,int maximum,unsigned long rgb)
{
    lv_meter_scale_t *scale;
    lv_meter_indicator_t *arc;
    if(!d || !parent || size<100 || size>480 || maximum<4 || maximum>10000) return -1;
    d->maximum=maximum;
    d->meter=lv_meter_create(parent);
    lv_obj_set_size(d->meter,size,size);
    lv_obj_set_style_bg_opa(d->meter,LV_OPA_TRANSP,0);
    lv_obj_set_style_border_width(d->meter,0,0);
    scale=lv_meter_add_scale(d->meter);
    lv_meter_set_scale_range(d->meter,scale,0,maximum,240,150);
    lv_meter_set_scale_ticks(d->meter,scale,81,1,8,lv_color_hex(rgb));
    lv_meter_set_scale_major_ticks(d->meter,scale,20,2,20,lv_color_hex(0xffffff),10);
    arc=lv_meter_add_arc(d->meter,scale,18,lv_color_hex(rgb),-3);
    lv_meter_set_indicator_start_value(d->meter,arc,0);
    lv_meter_set_indicator_end_value(d->meter,arc,maximum);
    d->shade=lv_meter_add_arc(d->meter,scale,12,lv_color_hex(n47_dial_dim(rgb)),-5);
    lv_meter_set_indicator_start_value(d->meter,d->shade,0);
    lv_meter_set_indicator_end_value(d->meter,d->shade,maximum);
    d->rim=lv_meter_add_arc(d->meter,scale,2,lv_color_hex(rgb),-1);
    lv_meter_set_indicator_start_value(d->meter,d->rim,0);
    lv_meter_set_indicator_end_value(d->meter,d->rim,maximum);
    d->needle=lv_meter_add_needle_line(d->meter,scale,3,lv_color_hex(0xffefd8),-5);
    d->scale=scale; d->arc=arc;
    d->needle->opa=LV_OPA_TRANSP;
    return 0;
}
static void n47_dial_update(N47SportDial *d,int value,int valid)
{
    if(!d || !d->meter) return;
    if(!valid) { d->needle->opa=LV_OPA_TRANSP; lv_obj_invalidate(d->meter); return; }
    if(value<0) value=0;
    if(value>d->maximum) value=d->maximum;
    lv_meter_set_indicator_value(d->meter,d->needle,value);
    d->needle->opa=LV_OPA_COVER;
    lv_obj_invalidate(d->meter);
}
static int n47_dial_color(N47SportDial *d,unsigned long rgb)
{
    if(!d || !d->meter || rgb>0xffffffUL) return -1;
    d->arc->type_data.arc.color=lv_color_hex(rgb);
    d->scale->tick_color=lv_color_hex(rgb);
    d->shade->type_data.arc.color=lv_color_hex(n47_dial_dim(rgb));
    d->rim->type_data.arc.color=lv_color_hex(rgb);
    lv_obj_invalidate(d->meter);
    return 0;
}
#endif
