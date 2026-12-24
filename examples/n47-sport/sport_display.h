#ifndef N47_SPORT_DISPLAY_H
#define N47_SPORT_DISPLAY_H
#include "sport_gfx.h"
typedef struct {
    N47SportGfx gfx;
    lv_color_t *pixels;
    lv_disp_draw_buf_t buffer;
    lv_disp_drv_t driver;
    lv_disp_t *display;
} N47SportDisplay;
/* LVGL initialized by process owner. Stable address, renderer thread only. */
static void n47_display_flush(lv_disp_drv_t *drv,const lv_area_t *area,lv_color_t *pixels)
{
    N47SportDisplay *d=drv->user_data;
    if(n47_gfx_blit(&d->gfx,area,pixels,lv_disp_flush_is_last(drv))) d->gfx.error=1;
    lv_disp_flush_ready(drv);
}
static int n47_display_open(N47SportDisplay *d,const CicFwGfxV1 *api)
{
    if(!d) return -1;
    memset(d,0,sizeof *d);
    if(n47_gfx_open(&d->gfx,api)) return -1;
    d->pixels=malloc(1280u*16u*sizeof(lv_color_t));
    if(!d->pixels) { n47_gfx_close(&d->gfx); return -1; }
    lv_disp_draw_buf_init(&d->buffer,d->pixels,NULL,1280u*16u);
    lv_disp_drv_init(&d->driver);
    d->driver.hor_res=1280; d->driver.ver_res=480;
    d->driver.draw_buf=&d->buffer; d->driver.flush_cb=n47_display_flush;
    d->driver.user_data=d;
    d->display=lv_disp_drv_register(&d->driver);
    if(!d->display) { free(d->pixels); d->pixels=NULL; n47_gfx_close(&d->gfx); return -1; }
    return 0;
}
static int n47_display_step(N47SportDisplay *d,unsigned elapsed)
{
    if(!d || !d->display || d->gfx.error) return -1;
    lv_tick_inc(elapsed); lv_timer_handler();
    return d->gfx.error?-1:0;
}
static int n47_display_close(N47SportDisplay *d)
{
    if(!d || !d->display) return -1;
    lv_disp_remove(d->display); d->display=NULL;
    free(d->pixels); d->pixels=NULL;
    return n47_gfx_close(&d->gfx);
}
#endif
