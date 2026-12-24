#ifndef N47_SPORT_STYLE_H
#define N47_SPORT_STYLE_H
#include "cicfw/ui.h"
/* Private Sport Displays layout; no shared SDK changes. */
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
#endif
