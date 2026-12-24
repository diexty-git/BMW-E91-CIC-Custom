#ifndef N47_SPORT_DIAG_CONTROLLER_H
#define N47_SPORT_DIAG_CONTROLLER_H
#include "sport_diag_job.h"
#include "sport_diag_view.h"
typedef struct { N47DiagView view; N47DiagJob job; N47IdentifyFn identify; int active; } N47DiagController;
/* Single owner thread; refresh only joins after worker completion.
 * On exit while active, cancel and defer destruction until refresh completes. */
static int n47_diag_controller_create(N47DiagController *c,lv_obj_t *parent,N47IdentifyFn fn)
{
    if(!c || !fn) return -1;
    memset(c,0,sizeof *c); c->identify=fn;
    return n47_diag_view_create(&c->view,parent);
}
static int n47_diag_controller_refresh(N47DiagController *c)
{
    unsigned state;
    CicFwDiagFrame f;
    if(!c || !c->view.root) return -1;
    if(!c->active || !n47_diag_job_finished(&c->job)) return 0;
    if(n47_diag_exclusive_join(&c->job,&state,&f)) return -1;
    c->active=0;
    n47_diag_view_update(&c->view,state,&f);
    return 1;
}
/* Returns 1 for exit allowed, 0 for handled/deferred, -1 for error. */
static int n47_diag_controller_key(N47DiagController *c,const CicFwKeyEventV1 *k)
{
    if(!c || !c->view.root || !k || k->struct_size<sizeof *k) return -1;
    if(!k->pressed) return 0;
    if(k->key==CICFW_KEY_BACK) {
        if(c->active) { n47_diag_job_cancel(&c->job); return 0; }
        return 1;
    }
    if(k->key==CICFW_KEY_PUSH && !c->active) {
        if(n47_diag_exclusive_start(&c->job,c->identify)) {
            n47_diag_view_update(&c->view,N47_FAILED,NULL); return -1;
        }
        c->active=1;
        n47_diag_view_update(&c->view,N47_WAIT,NULL);
    }
    return 0;
}
static int n47_diag_controller_destroy(N47DiagController *c)
{
    if(!c || c->active) return -1;
    n47_diag_view_destroy(&c->view);
    return 0;
}
#endif
