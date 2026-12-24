#ifndef N47_SPORT_SETTINGS_KEYS_H
#define N47_SPORT_SETTINGS_KEYS_H
#include "sport_settings_view.h"
enum { N47_SETTINGS_IGNORED,N47_SETTINGS_CHANGED,N47_SETTINGS_COMMIT,N47_SETTINGS_CANCEL };
/* Renderer thread: caller handles apply and queues disk save on COMMIT. */
static int n47_settings_key(N47SettingsView *v,N47SportSettings *s,N47SportConfig *out,const CicFwKeyEventV1 *k)
{
    unsigned steps;
    if(!v || !v->root || !s || !s->active || !k || k->struct_size<sizeof *k || !k->pressed) return N47_SETTINGS_IGNORED;
    switch(k->key) {
    case CICFW_KEY_BACK:
        n47_settings_finish(s,out,0); return N47_SETTINGS_CANCEL;
    case CICFW_KEY_PUSH:
        return n47_settings_finish(s,out,1)==0?N47_SETTINGS_COMMIT:N47_SETTINGS_IGNORED;
    case CICFW_KEY_UP:
        s->field=(s->field+N47_SETTING_COUNT-1)%N47_SETTING_COUNT; break;
    case CICFW_KEY_DOWN:
        s->field=(s->field+1)%N47_SETTING_COUNT; break;
    case CICFW_KEY_CW: case CICFW_KEY_CCW:
        steps=k->steps>32?32:k->steps;
        if(!steps) return N47_SETTINGS_IGNORED;
        while(steps--) n47_settings_adjust(s,k->key==CICFW_KEY_CW?1:-1);
        break;
    default: return N47_SETTINGS_IGNORED;
    }
    n47_settings_view_update(v,s);
    return N47_SETTINGS_CHANGED;
}
#endif
