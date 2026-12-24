#ifndef N47_SPORT_CONFIG_H
#define N47_SPORT_CONFIG_H
#include <stdio.h>
#include <string.h>
#include "sport_style.h"
typedef struct { unsigned theme,page,power,torque; } N47SportConfig;
static int n47_config_valid(const N47SportConfig *c)
{
    return c && c->theme<N47_THEME_COUNT && c->page<2 &&
           c->power>=200 && c->power<=500 && c->torque>=400 && c->torque<=1000;
}
static void n47_config_defaults(N47SportConfig *c)
{
    c->theme=0; c->page=0; c->power=200; c->torque=400;
}
/* Strict canonical format. Invalid input never changes the destination. */
static int n47_config_parse(const char *text,N47SportConfig *out)
{
    N47SportConfig c;
    char canonical[128];
    if(!text || !out || strlen(text)>=sizeof canonical) return -1;
    if(sscanf(text,"version=1\ntheme=%3u\npage=%3u\npower=%3u\ntorque=%4u",
              &c.theme,&c.page,&c.power,&c.torque)!=4 || !n47_config_valid(&c)) return -1;
    snprintf(canonical,sizeof canonical,"version=1\ntheme=%u\npage=%u\npower=%u\ntorque=%u\n",
             c.theme,c.page,c.power,c.torque);
    if(strcmp(text,canonical)) return -1;
    *out=c; return 0;
}
static int n47_config_format(const N47SportConfig *c,char *out,unsigned cap)
{
    int n;
    if(!n47_config_valid(c) || !out || !cap) return -1;
    n=snprintf(out,cap,"version=1\ntheme=%u\npage=%u\npower=%u\ntorque=%u\n",
               c->theme,c->page,c->power,c->torque);
    return n>=0 && (unsigned)n<cap?0:-1;
}
#endif
