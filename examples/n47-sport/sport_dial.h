#ifndef N47_SPORT_DIAL_H
#define N47_SPORT_DIAL_H
#include "cicfw/ui.h"
#include "sport_gauge.h"
typedef struct { lv_obj_t *meter; lv_meter_indicator_t *needle, *arc, *shade, *rim; lv_meter_scale_t *scale; int maximum, triangle, value, valid, target, from; unsigned elapsed; } N47SportDial;
static unsigned long n47_dial_dim(unsigned long rgb)
{
    return ((rgb & 0xfcfcfcUL)>>2);
}
/* Draw the optional pointer after the meter has drawn its scales. */
static void n47_dial_draw_pointer(lv_event_t *e)
{
    N47SportDial *d=lv_event_get_user_data(e);
    lv_draw_ctx_t *ctx;
    lv_area_t a;
    lv_point_t points[3];
    N47GaugePoint p[3];
    lv_draw_rect_dsc_t desc;
    int angle,radius,i;
    if(!d->triangle || !d->valid) return;
    ctx=lv_event_get_draw_ctx(e);
    lv_obj_get_coords(d->meter,&a);
    radius=lv_obj_get_width(d->meter)/2-12;
    angle=(n47_gauge_angle(d->value,d->maximum)+5)/10;
    n47_gauge_triangle((a.x1+a.x2)/2,(a.y1+a.y2)/2,radius,
                       lv_trigo_sin((angle+90)%360),lv_trigo_sin(angle%360),p);
    for(i=0;i<3;i++) { points[i].x=p[i].x; points[i].y=p[i].y; }
    lv_draw_rect_dsc_init(&desc);
    desc.bg_color=lv_color_hex(0xffefd8);
    desc.bg_opa=LV_OPA_COVER;
    lv_draw_polygon(ctx,&desc,points,3);
}
/* Experimental standalone dial; parent owns the LVGL object. */
static int n47_dial_create(N47SportDial *d,lv_obj_t *parent,int size,int maximum,unsigned long rgb)
{
    lv_meter_scale_t *scale;
    lv_meter_indicator_t *arc;
    if(!d || !parent || size<100 || size>480 || maximum<4 || maximum>10000) return -1;
    d->maximum=maximum;
    d->triangle=0; d->value=0; d->valid=0; d->target=0; d->from=0; d->elapsed=220;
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
    lv_obj_add_event_cb(d->meter,n47_dial_draw_pointer,LV_EVENT_DRAW_POST,d);
    return 0;
}
static void n47_dial_update(N47SportDial *d,int value,int valid)
{
    if(!d || !d->meter) return;
    d->valid=!!valid;
    if(!valid) { d->needle->opa=LV_OPA_TRANSP; lv_obj_invalidate(d->meter); return; }
    if(value<0) value=0;
    if(value>d->maximum) value=d->maximum;
    lv_meter_set_indicator_value(d->meter,d->needle,value);
    d->value=value;
    d->needle->opa=d->triangle?LV_OPA_TRANSP:LV_OPA_COVER;
    lv_obj_invalidate(d->meter);
}
/* Target updates and animation run on the renderer thread. Invalid readings
 * hide immediately, and recovery begins at the first valid measurement. */
static void n47_dial_target(N47SportDial *d,int value,int valid)
{
    if(!d || !d->meter) return;
    if(value<0) value=0;
    if(value>d->maximum) value=d->maximum;
    if(!valid || !d->valid) {
        d->target=d->from=value; d->elapsed=220;
        n47_dial_update(d,value,valid);
    } else if(value!=d->target) {
        d->from=d->value; d->target=value; d->elapsed=0;
    }
}
static void n47_dial_step(N47SportDial *d,unsigned elapsed)
{
    int delta;
    if(!d || !d->valid || d->elapsed>=220) return;
    d->elapsed+=elapsed>220?220:elapsed;
    if(d->elapsed>220) d->elapsed=220;
    delta=d->target-d->from;
    n47_dial_update(d,d->from+delta*(int)d->elapsed/220,1);
}
static void n47_dial_triangle(N47SportDial *d,int enabled)
{
    if(!d || !d->meter) return;
    d->triangle=!!enabled;
    d->needle->opa=(d->valid && !d->triangle)?LV_OPA_COVER:LV_OPA_TRANSP;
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
static int n47_dial_limit(N47SportDial *d,int maximum)
{
    if(!d || !d->meter || maximum<4 || maximum>10000) return -1;
    d->maximum=maximum;
    lv_meter_set_scale_range(d->meter,d->scale,0,maximum,240,150);
    lv_meter_set_indicator_end_value(d->meter,d->arc,maximum);
    lv_meter_set_indicator_end_value(d->meter,d->shade,maximum);
    lv_meter_set_indicator_end_value(d->meter,d->rim,maximum);
    n47_dial_update(d,d->value,d->valid);
    d->target=d->from=d->value; d->elapsed=220;
    return 0;
}
#endif
