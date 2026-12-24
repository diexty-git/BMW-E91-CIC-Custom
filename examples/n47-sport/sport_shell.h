#ifndef N47_SPORT_SHELL_H
#define N47_SPORT_SHELL_H
#include "sport_app.h"
#include "sport_diag_controller.h"
typedef struct { N47SportApp sport; N47DiagController diag; N47IdentifyFn identify; } N47SportShell;
/* Renderer owner only; DOWN opens diagnostics, PUSH starts identification.
 * Caller must provide an exclusive diagnostic transport and schedule refresh. */
static int n47_shell_create(N47SportShell *s,lv_obj_t *parent,const N47SportConfig *cfg,N47IdentifyFn fn)
{
    if(!s || !fn) return -1;
    memset(s,0,sizeof *s); s->identify=fn;
    return n47_app_create(&s->sport,parent,cfg);
}
static int n47_shell_key(N47SportShell *s,const CicFwKeyEventV1 *k)
{
    int r;
    if(!s || !k || k->struct_size<sizeof *k || !k->pressed) return N47_APP_IGNORED;
    if(s->diag.view.root) {
        r=n47_diag_controller_key(&s->diag,k);
        if(r==1) n47_diag_controller_destroy(&s->diag);
        return N47_APP_HANDLED;
    }
    if(k->key==CICFW_KEY_DOWN && !s->sport.settings.active) {
        if(n47_diag_controller_create(&s->diag,s->sport.panel.root,s->identify)) return N47_APP_IGNORED;
        return N47_APP_HANDLED;
    }
    return n47_app_key(&s->sport,k);
}
static int n47_shell_refresh(N47SportShell *s)
{
    if(!s) return -1;
    return s->diag.view.root?n47_diag_controller_refresh(&s->diag):0;
}
static int n47_shell_destroy(N47SportShell *s)
{
    if(!s || s->diag.active) return -1;
    n47_diag_controller_destroy(&s->diag);
    n47_app_destroy(&s->sport);
    return 0;
}
#endif
