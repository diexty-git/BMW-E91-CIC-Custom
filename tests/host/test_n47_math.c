#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "cicfw/n47_display.h"

static void set(CicFwN47Values *v,unsigned id,double value,cicfw_u32 ms)
{
    v->signal[id].value=value;v->signal[id].updated=ms;v->signal[id].valid=1;v->signal[id].span_ms=0;
}
static void near(double got,double want)
{
    assert(fabs(got-want)<1e-8);
}
int main(void)
{
    CicFwN47Values v;
    CicFwN47Display d;
    double kw,ps,bar;
    memset(&v,0,sizeof v);
    set(&v,N47_RPM,4000,100);
    set(&v,N47_TORQUE_NM,300,600);
    set(&v,N47_BOOST_ABS_KPA,230,100);
    set(&v,N47_AMBIENT_KPA,100,600);
    cicfw_n47_display_capture(&v,600,1500,&d);
    assert(d.power_valid && d.boost_valid);
    near(d.kw,4000.0*300.0*2.0*acos(-1.0)/60.0/1000.0);
    near(d.ps,d.kw*1000.0/735.49875);
    near(d.boost_bar,1.3);
    set(&v,N47_TORQUE_NM,300,601);
    set(&v,N47_AMBIENT_KPA,100,601);
    cicfw_n47_display_capture(&v,601,1500,&d);
    assert(!d.power_valid && !d.boost_valid && d.kw==0 && d.boost_bar==0);
    set(&v,N47_RPM,0,601);
    set(&v,N47_BOOST_ABS_KPA,90,601);
    cicfw_n47_display_capture(&v,601,1500,&d);
    assert(d.power_valid && d.kw==0 && d.ps==0 && d.boost_valid);
    near(d.boost_bar,-0.1);
    cicfw_n47_display_capture(&v,2100,1500,&d);
    assert(d.power_valid && d.boost_valid);
    cicfw_n47_display_capture(&v,2101,1500,&d);
    assert(!d.power_valid && !d.boost_valid);
    set(&v,N47_RPM,NAN,601);
    assert(!cicfw_n47_power(&v,601,1500,&kw,&ps) && kw==0 && ps==0);
    set(&v,N47_RPM,INFINITY,601);
    assert(!cicfw_n47_power(&v,601,1500,&kw,&ps));
    set(&v,N47_RPM,6501,601);
    assert(!cicfw_n47_power(&v,601,1500,&kw,&ps));
    set(&v,N47_RPM,6500,601);
    set(&v,N47_TORQUE_NM,1000,601);
    assert(cicfw_n47_power(&v,601,1500,&kw,&ps));
    near(kw,6500.0*1000.0*2.0*acos(-1.0)/60.0/1000.0);
    assert(!cicfw_n47_power(&v,601,1500,&kw,&kw) && kw==0);
    set(&v,N47_TORQUE_NM,-1,601);
    assert(!cicfw_n47_power(&v,601,1500,&kw,&ps));
    set(&v,N47_AMBIENT_KPA,49,601);
    assert(!cicfw_n47_gauge_boost(&v,601,1500,&bar) && bar==0);
    set(&v,N47_AMBIENT_KPA,INFINITY,601);
    assert(!cicfw_n47_gauge_boost(&v,601,1500,&bar));
    set(&v,N47_RPM,3000,0xffffff00u);
    set(&v,N47_TORQUE_NM,350,0x10u);
    cicfw_n47_display_capture(&v,0x20u,1500,&d);
    assert(d.power_valid);
    v.signal[N47_TORQUE_NM].span_ms=300;
    cicfw_n47_display_capture(&v,0x200u,1500,&d);
    assert(!d.power_valid && d.status[N47_TORQUE_NM]==N47_VALID);
    cicfw_n47_display_capture(&v,0x20u,1500,&d);
    assert(!d.power_valid && d.status[N47_TORQUE_NM]==N47_STALE);
    v.signal[N47_TORQUE_NM].span_ms=501;
    cicfw_n47_display_capture(&v,0x200u,1500,&d);
    assert(!d.power_valid && d.status[N47_TORQUE_NM]==N47_MISSING);
    v.signal[N47_TORQUE_NM].span_ms=0;
    cicfw_n47_display_capture(&v,0x20u,1500,&d);
    assert(d.power_valid);
    near(d.kw,350.0*3000.0*2.0*acos(-1.0)/60.0/1000.0);
    cicfw_n47_values_invalidate(&v);
    cicfw_n47_display_capture(&v,0x20u,1500,&d);
    assert(!d.power_valid && d.status[N47_RPM]==N47_MISSING);
    puts("N47 power/boost math and freshness OK");
    return 0;
}
