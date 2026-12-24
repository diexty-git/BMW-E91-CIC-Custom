#ifndef N47_SPORT_INPUT_H
#define N47_SPORT_INPUT_H
#include "sport_panel.h"
enum { N47_INPUT_IGNORED, N47_INPUT_HANDLED, N47_INPUT_EXIT };
typedef struct { unsigned theme,preview,editing; } N47SportInput;
/* Renderer thread only. PUSH opens/commits palette preview; BACK cancels or exits.
 * OPTION is not exposed as a key by the current SDK. */
static int n47_input_key(N47SportPanel *p,N47SportInput *s,const CicFwKeyEventV1 *k)
{
    unsigned steps;
    int dir;
    if(!p || !p->root || !s || !k || k->struct_size<sizeof *k || !k->pressed ||
       s->theme>=N47_THEME_COUNT || s->preview>=N47_THEME_COUNT) return N47_INPUT_IGNORED;
    if(k->key==CICFW_KEY_BACK) {
        if(!s->editing) return N47_INPUT_EXIT;
        n47_panel_theme(p,s->theme); s->preview=s->theme; s->editing=0;
        return N47_INPUT_HANDLED;
    }
    if(k->key==CICFW_KEY_PUSH) {
        if(s->editing) { s->theme=s->preview; s->editing=0; }
        else { s->preview=s->theme; s->editing=1; }
        return N47_INPUT_HANDLED;
    }
    if(k->key!=CICFW_KEY_CW && k->key!=CICFW_KEY_CCW) return N47_INPUT_IGNORED;
    steps=k->steps>32?32:k->steps;
    if(!steps) return N47_INPUT_IGNORED;
    dir=k->key==CICFW_KEY_CW?1:-1;
    if(s->editing) {
        while(steps--) s->preview=(s->preview+N47_THEME_COUNT+dir)%N47_THEME_COUNT;
        n47_panel_theme(p,s->preview);
    } else n47_panel_page(p,(p->page+steps)%2);
    return N47_INPUT_HANDLED;
}
#endif
