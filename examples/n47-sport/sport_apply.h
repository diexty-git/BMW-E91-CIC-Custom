#ifndef N47_SPORT_APPLY_H
#define N47_SPORT_APPLY_H
#include "sport_config.h"
#include "sport_input.h"
static int n47_config_apply(N47SportPanel *p,N47SportInput *input,const N47SportConfig *c)
{
    if(!p || !p->root || !input || !n47_config_valid(c)) return -1;
    n47_dial_limit(&p->power,c->power);
    n47_dial_limit(&p->torque,c->torque);
    n47_panel_theme(p,c->theme);
    n47_panel_page(p,c->page);
    input->theme=c->theme; input->preview=c->theme; input->editing=0;
    return 0;
}
#endif
