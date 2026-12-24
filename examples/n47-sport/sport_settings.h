#ifndef N47_SPORT_SETTINGS_H
#define N47_SPORT_SETTINGS_H
#include "sport_apply.h"
enum { N47_SETTING_THEME,N47_SETTING_PAGE,N47_SETTING_POWER,N47_SETTING_TORQUE,N47_SETTING_COUNT };
typedef struct { N47SportConfig draft; unsigned active,field; } N47SportSettings;
static int n47_settings_begin(N47SportSettings *s,const N47SportConfig *c)
{
    if(!s || !n47_config_valid(c)) return -1;
    s->draft=*c; s->active=1; s->field=0; return 0;
}
static int n47_settings_adjust(N47SportSettings *s,int direction)
{
    unsigned *v,lo,hi,step;
    if(!s || !s->active || (direction!=1 && direction!=-1)) return -1;
    switch(s->field) {
    case N47_SETTING_THEME: v=&s->draft.theme; lo=0; hi=N47_THEME_COUNT-1; step=1; break;
    case N47_SETTING_PAGE: v=&s->draft.page; lo=0; hi=1; step=1; break;
    case N47_SETTING_POWER: v=&s->draft.power; lo=200; hi=500; step=50; break;
    case N47_SETTING_TORQUE: v=&s->draft.torque; lo=400; hi=1000; step=100; break;
    default: return -1;
    }
    if(direction>0) *v=hi-*v<step?hi:*v+step;
    else *v=*v-lo<step?lo:*v-step;
    return 0;
}
static int n47_settings_finish(N47SportSettings *s,N47SportConfig *out,int confirm)
{
    if(!s || !s->active || (confirm && (!out || !n47_config_valid(&s->draft)))) return -1;
    if(confirm) *out=s->draft;
    s->active=0; return 0;
}
#endif
