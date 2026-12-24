#ifndef N47_SPORT_STYLE_H
#define N47_SPORT_STYLE_H
#include "cicfw/ui.h"
/* Private Sport Displays presentation settings; no shared SDK changes.
 * Gauge limits are presentation limits, not engine plausibility limits. */
enum { N47_SPORT_POWER_MAX=300, N47_SPORT_TORQUE_MAX=600 };
static void n47_sport_create_tiles(CicFwUi *ui,lv_obj_t **power,lv_obj_t **torque,
                                  lv_obj_t **rpm,lv_obj_t **boost)
{
    *power=cicfw_ui_gauge(ui,"Estimated power (PS)",0,N47_SPORT_POWER_MAX);
    *torque=cicfw_ui_gauge(ui,"Torque (Nm)",0,N47_SPORT_TORQUE_MAX);
    *rpm=cicfw_ui_card(ui,"Engine speed","--","rpm",0);
    *boost=cicfw_ui_card(ui,"Boost","--","bar",0);
}
static void n47_sport_layout(CicFwUi *ui,lv_obj_t *power,lv_obj_t *torque,
                            lv_obj_t *rpm,lv_obj_t *boost,int width)
{
    lv_obj_t *content;
    content=cicfw_ui_content(ui);
    lv_obj_set_pos(content,12,65);
    lv_obj_set_size(content,width-24,370);
    lv_obj_set_layout(content,0);
    lv_obj_set_pos(power,8,8);
    lv_obj_set_pos(torque, 340,8);
    lv_obj_set_pos(rpm,width-310,8);
    lv_obj_set_pos(boost,width-310,150);
}
enum { N47_THEME_CLASSIC, N47_THEME_M, N47_THEME_DIGITAL, N47_THEME_NIGHT, N47_THEME_M_LIGHT_BLUE, N47_THEME_M_DARK_BLUE, N47_THEME_WHITE, N47_THEME_COUNT };
typedef struct { unsigned long background, tile, accent, text; } N47SportPalette;
/* BMW-inspired display approximations, not measured OEM calibration. */
static const N47SportPalette n47_palettes[N47_THEME_COUNT]={
    {0x101010,0x24201c,0xff7800,0xffffff},
    {0x16191e,0x262b33,0xe22718,0xffffff},
    {0x101d2c,0x203449,0x0066b1,0xe8f5ff},
    {0x080808,0x1b1010,0x9c3922,0xe4a58c},
    {0x101820,0x20303b,0x81c4ff,0xffffff},
    {0x101321,0x20283b,0x16588e,0xe8f5ff},
    {0x101010,0x242424,0xe5e5e5,0xffffff}
};
static void n47_sport_color_tile(lv_obj_t *tile,const N47SportPalette *p)
{
    unsigned i;
    lv_obj_set_style_bg_color(tile,lv_color_hex(p->tile),0);
    lv_obj_set_style_border_color(tile,lv_color_hex(p->accent),0);
    lv_obj_set_style_border_width(tile,2,0);
    for(i=0;i<lv_obj_get_child_cnt(tile);i++) {
        lv_obj_t *child=lv_obj_get_child(tile,i);
        if(lv_obj_check_type(child,&lv_label_class))
            lv_obj_set_style_text_color(child,lv_color_hex(p->text),0);
    }
}
#endif
