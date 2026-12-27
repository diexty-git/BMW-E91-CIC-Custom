#ifndef CICFW_N47_DISPLAY_H
#define CICFW_N47_DISPLAY_H
#include "cicfw/n47_derived.h"
#include <string.h>

typedef struct {
    cicfw_u32 captured;
    unsigned status[N47_SIGNAL_COUNT];
    double value[N47_SIGNAL_COUNT];
    unsigned power_valid, boost_valid;
    double kw, ps, boost_bar;
} CicFwN47Display;

/* Caller owns source exclusively during capture. Publish the completed
 * snapshot using a synchronized handoff; this function is not a lock.
 * Derived pairs must be fresh and sampled within 500 ms of each other. */
static int n47_pair_close(cicfw_u32 a,cicfw_u32 b)
{
    return (cicfw_u32)(a-b)<=500u || (cicfw_u32)(b-a)<=500u;
}
/* The endpoints of every constituent sample must fit a single 500 ms
 * window, including compound readings such as OBD percent/reference torque. */
static int n47_signal_pair_close(const CicFwN47Value *a,const CicFwN47Value *b)
{
    return a->span_ms<=500u && b->span_ms<=500u &&
        n47_pair_close(a->updated,b->updated) &&
        n47_pair_close(a->updated+a->span_ms,b->updated) &&
        n47_pair_close(a->updated,b->updated+b->span_ms) &&
        n47_pair_close(a->updated+a->span_ms,b->updated+b->span_ms);
}
static void cicfw_n47_display_capture(const CicFwN47Values *v,cicfw_u32 now,
                                     cicfw_u32 age,CicFwN47Display *out)
{
    unsigned i;
    if(!out) return;
    memset(out,0,sizeof *out);
    out->captured=now;
    if(!v) return;
    for(i=0;i<N47_SIGNAL_COUNT;i++) {
        out->status[i]=cicfw_n47_value_status(&v->signal[i],now,age);
        if(out->status[i]==N47_VALID) out->value[i]=v->signal[i].value;
    }
    if(n47_signal_pair_close(&v->signal[N47_RPM],&v->signal[N47_TORQUE_NM]))
        out->power_valid=cicfw_n47_power(v,now,age,&out->kw,&out->ps);
    if(n47_signal_pair_close(&v->signal[N47_BOOST_ABS_KPA],&v->signal[N47_AMBIENT_KPA]))
        out->boost_valid=cicfw_n47_gauge_boost(v,now,age,&out->boost_bar);
}
#endif
