#ifndef CICFW_N47_DERIVED_H
#define CICFW_N47_DERIVED_H
#include "cicfw/n47_values.h"

/* Broad plausibility bounds, not calibrated N47 limits. Comparisons reject
 * NaN and infinity. Outputs are cleared on failure; caller must check return.
 * Input torque must be validated engine torque, not requested torque. */
static int cicfw_n47_power(const CicFwN47Values *v,cicfw_u32 now,
                           cicfw_u32 age,double *kw,double *ps)
{
    double rpm,nm;
    if(kw) *kw=0;
    if(ps) *ps=0;
    if(!v || !kw || !ps || kw==ps) return 0;
    if(cicfw_n47_value_status(&v->signal[N47_RPM],now,age)!=N47_VALID ||
       cicfw_n47_value_status(&v->signal[N47_TORQUE_NM],now,age)!=N47_VALID) return 0;
    rpm=v->signal[N47_RPM].value;
    nm=v->signal[N47_TORQUE_NM].value;
    if(!(rpm>=0 && rpm<=6500 && nm>=0 && nm<=1000)) return 0;
    *kw=rpm*nm*0.00010471975511965977;
    *ps=*kw/0.73549875;
    return 1;
}
static int cicfw_n47_gauge_boost(const CicFwN47Values *v,cicfw_u32 now,
                                 cicfw_u32 age,double *bar)
{
    double absolute,ambient;
    if(!bar) return 0;
    *bar=0;
    if(!v || cicfw_n47_value_status(&v->signal[N47_BOOST_ABS_KPA],now,age)!=N47_VALID ||
       cicfw_n47_value_status(&v->signal[N47_AMBIENT_KPA],now,age)!=N47_VALID) return 0;
    absolute=v->signal[N47_BOOST_ABS_KPA].value;
    ambient=v->signal[N47_AMBIENT_KPA].value;
    if(!(absolute>=0 && absolute<=500 && ambient>=50 && ambient<=120)) return 0;
    *bar=(absolute-ambient)/100.0;
    return 1;
}
#endif
