#ifndef N47_SPORT_SIM_H
#define N47_SPORT_SIM_H
#include "cicfw/n47_display.h"
/* Host preview only: illustrative warm-engine drive cycle, never ECU data.
 * Power is derived using the same display pipeline as measurements. */
static void n47_sim_sample(cicfw_u32 ms,CicFwN47Values *v)
{
    static const struct { unsigned ms; int rpm,nm,kpa; } points[]={
        {0,800,25,103},{1500,1400,130,135},{3500,2100,320,235},
        {6000,3800,290,240},{6500,2600,120,165},{8800,3500,310,238},
        {10000,2200,20,110},{12000,800,25,103}
    };
    unsigned i,t=ms%12000u;
    double f;
    memset(v,0,sizeof *v);
    for(i=1;i<sizeof points/sizeof points[0]-1 && t>points[i].ms;i++);
    f=(double)(t-points[i-1].ms)/(points[i].ms-points[i-1].ms);
#define N47_SIM_SET(id,x) do { v->signal[id].value=(x); v->signal[id].updated=ms; v->signal[id].valid=1; } while(0)
    N47_SIM_SET(N47_RPM,points[i-1].rpm+f*(points[i].rpm-points[i-1].rpm));
    N47_SIM_SET(N47_TORQUE_NM,points[i-1].nm+f*(points[i].nm-points[i-1].nm));
    N47_SIM_SET(N47_BOOST_ABS_KPA,points[i-1].kpa+f*(points[i].kpa-points[i-1].kpa));
    N47_SIM_SET(N47_AMBIENT_KPA,100);
    N47_SIM_SET(N47_OIL_C,89+3*f);
    N47_SIM_SET(N47_COOLANT_C,88);
    N47_SIM_SET(N47_INTAKE_C,24+6*f);
#undef N47_SIM_SET
}
#endif
