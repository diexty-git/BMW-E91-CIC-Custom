#ifndef N47_SPORT_OBD_H
#define N47_SPORT_OBD_H
#include "cicfw/n47_display.h"
/* Offline SAE J1979 Mode 01 decoder. No CAN/MOIP calls. The capture
 * owner selects one ECU before ingesting, and passes reassembled payloads. */
typedef struct {
    CicFwN47Values values;
    CicFwN47Value actual_percent, reference_nm;
    cicfw_u32 last, source;
    int seen;
} N47Obd;
static void n47_obd_init(N47Obd *o,cicfw_u32 source)
{
    memset(o,0,sizeof *o);o->source=source;
}
static void n47_obd_set(CicFwN47Value *v,cicfw_u32 now,double x)
{v->value=x;v->updated=now;v->valid=1;v->span_ms=0;}
static void n47_obd_torque(N47Obd *o,cicfw_u32 now)
{
    CicFwN47Value *p=&o->actual_percent,*r=&o->reference_nm;
    CicFwN47Value *t=&o->values.signal[N47_TORQUE_NM];
    double nm;
    cicfw_u32 pa,ra;
    t->valid=0;
    if(cicfw_n47_value_status(p,now,1500u)!=N47_VALID ||
       cicfw_n47_value_status(r,now,1500u)!=N47_VALID ||
       !n47_pair_close(p->updated,r->updated))return;
    nm=p->value*r->value/100.0;
    /* Current sport gauges show positive driving torque only. */
    if(nm>=0 && nm<=1000 && r->value>0 && r->value<=1000){
        pa=(cicfw_u32)(now-p->updated);ra=(cicfw_u32)(now-r->updated);
        n47_obd_set(t,pa>ra?p->updated:r->updated,nm);
        t->span_ms=pa>ra?pa-ra:ra-pa;
    }
}
/* 1 accepted, 0 unsupported PID, -1 malformed / wrong source / out of order.
 * Never map a demanded-torque PID or use a cached value from another ECU. */
static int n47_obd_ingest(N47Obd *o,cicfw_u32 source,cicfw_u32 now,
                          const unsigned char *req,unsigned req_len,
                          const unsigned char *reply,unsigned len)
{
    unsigned pid,need=3,signal=N47_SIGNAL_COUNT,a,b=0;
    double x=0,lo=0,hi=0;
    if(!o || source!=o->source || !req || req_len!=2 || req[0]!=1 ||
       !reply || len<2 || reply[0]!=0x41 || reply[1]!=req[1] ||
       (o->seen && (cicfw_u32)(now-o->last)>=0x80000000u))return -1;
    pid=req[1];
    switch(pid){
    case 0x05:signal=N47_COOLANT_C;lo=-40;hi=150;break;
    case 0x0b:signal=N47_BOOST_ABS_KPA;hi=255;break;
    case 0x0c:signal=N47_RPM;need=4;hi=6500;break;
    case 0x0d:signal=N47_SPEED_KMH;hi=255;break;
    case 0x0f:signal=N47_INTAKE_C;lo=-40;hi=150;break;
    case 0x33:signal=N47_AMBIENT_KPA;lo=50;hi=120;break;
    case 0x42:signal=N47_VOLTAGE_V;need=4;hi=32;break;
    case 0x5c:signal=N47_OIL_C;lo=-40;hi=180;break;
    case 0x5e:signal=N47_FUEL_LPH;need=4;hi=150;break;
    case 0x62:break;
    case 0x63:need=4;break;
    default:return 0;
    }
    if(len!=need)return -1;
    a=reply[2];if(need==4)b=reply[3];
    switch(pid){
    case 0x05:case 0x0f:case 0x5c:x=(int)a-40;break;
    case 0x0c:x=(a*256u+b)/4.0;break;
    case 0x42:x=(a*256u+b)/1000.0;break;
    case 0x5e:x=(a*256u+b)*0.05;break;
    case 0x62:x=(int)a-125;break;
    case 0x63:x=a*256u+b;break;
    default:x=a;break;
    }
    /* A structurally valid but implausible reply still advances the clock.
     * An older response must not resurrect the invalidated reading. */
    o->last=now;o->seen=1;
    if(signal<N47_SIGNAL_COUNT){
        if(x<lo || x>hi){o->values.signal[signal].valid=0;return -1;}
        n47_obd_set(&o->values.signal[signal],now,x);
    }else if(pid==0x62)n47_obd_set(&o->actual_percent,now,x);
    else if(x>0 && x<=1000)n47_obd_set(&o->reference_nm,now,x);
    else {o->reference_nm.valid=0;o->values.signal[N47_TORQUE_NM].valid=0;return -1;}
    n47_obd_torque(o,now);
    return 1;
}
#endif
