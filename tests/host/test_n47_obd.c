#include <assert.h>
#include "../../examples/n47-sport/sport_obd_replay.h"
static int feed(N47Obd *o,unsigned t,unsigned pid,unsigned a,unsigned b,unsigned len)
{
    unsigned char req[]={1,(unsigned char)pid},response[]={0x41,(unsigned char)pid,(unsigned char)a,(unsigned char)b};
    return n47_obd_ingest(o,0x7e8,t,req,2,response,len);
}
int main(void)
{
    N47Obd o;CicFwN47Display d;FILE *f;unsigned ms,src,len;unsigned char req[2],reply[4];
    n47_obd_init(&o,0x7e8);
    assert(feed(&o,0,0x0c,0x2e,0xe0,4)==1);
    assert(feed(&o,0,0x62,225,0,3)==1);
    assert(feed(&o,100,0x63,1,94,4)==1); /* 350 Nm */
    assert(feed(&o,100,0x0b,235,0,3)==1);
    assert(feed(&o,100,0x33,100,0,3)==1);
    assert(feed(&o,100,0x05,128,0,3)==1);
    assert(feed(&o,100,0x5c,130,0,3)==1);
    assert(feed(&o,100,0x42,0x36,0xb0,4)==1);
    assert(feed(&o,100,0x0d,75,0,3)==1);
    assert(feed(&o,100,0x0f,65,0,3)==1);
    assert(feed(&o,100,0x5e,0,200,4)==1);
    cicfw_n47_display_capture(&o.values,100,1500,&d);
    assert(d.power_valid && d.ps>149.4 && d.ps<149.6);
    assert(d.boost_valid && d.boost_bar>1.34 && d.boost_bar<1.36);
    assert(d.value[N47_COOLANT_C]==88 && d.value[N47_OIL_C]==90);
    assert(d.value[N47_SPEED_KMH]==75 && d.value[N47_INTAKE_C]==25);
    assert(d.value[N47_VOLTAGE_V]>13.99 && d.value[N47_FUEL_LPH]==10);
    assert(feed(&o,101,0x61,250,0,3)==0);
    assert(feed(&o,99,0x0c,1,0,4)==-1);
    assert(feed(&o,102,0x0c,1,0,3)==-1);
    {unsigned char q[]={1,12},r[]={0x41,12,0,0};
     assert(n47_obd_ingest(&o,0x7e9,103,q,2,r,4)==-1);
     r[1]=13;assert(n47_obd_ingest(&o,0x7e8,103,q,2,r,4)==-1);
     r[0]=0x7f;assert(n47_obd_ingest(&o,0x7e8,103,q,2,r,4)==-1);}
    cicfw_n47_display_capture(&o.values,1500,1500,&d);
    assert(!d.power_valid);
    assert(feed(&o,700,0x62,225,0,3)==1);
    assert(!o.values.signal[N47_TORQUE_NM].valid);
    assert(feed(&o,701,0x63,1,94,4)==1 && o.values.signal[N47_TORQUE_NM].valid);
    assert(feed(&o,702,0x62,100,0,3)==1 && !o.values.signal[N47_TORQUE_NM].valid);
    assert(feed(&o,703,0x0c,255,255,4)==-1 && !o.values.signal[N47_RPM].valid);
    assert(feed(&o,702,0x0c,0x2e,0xe0,4)==-1 && !o.values.signal[N47_RPM].valid);
    assert(feed(&o,704,0x0c,0x2e,0xe0,4)==1 && o.values.signal[N47_RPM].valid);
    assert(feed(&o,705,0x63,0,0,4)==-1 && !o.values.signal[N47_TORQUE_NM].valid);
    assert(feed(&o,704,0x63,1,94,4)==-1 && !o.reference_nm.valid);
    n47_obd_init(&o,0x7e8);
    assert(feed(&o,0xffffff00u,0x62,225,0,3)==1);
    assert(feed(&o,0x10,0x63,1,94,4)==1 && o.values.signal[N47_TORQUE_NM].valid);
    /* Torque can be valid while RPM is too far from its newer constituent. */
    n47_obd_init(&o,0x7e8);
    assert(feed(&o,0,0x0c,0x2e,0xe0,4)==1);
    assert(feed(&o,500,0x62,225,0,3)==1);
    assert(feed(&o,1000,0x63,1,94,4)==1);
    cicfw_n47_display_capture(&o.values,1000,1500,&d);
    assert(d.status[N47_TORQUE_NM]==N47_VALID && !d.power_valid);
    assert(feed(&o,1000,0x0c,0x2e,0xe0,4)==1);
    cicfw_n47_display_capture(&o.values,1000,1500,&d);
    assert(d.power_valid);
    f=tmpfile();assert(f);fputs("0 7E8 010C 410C2EE0\n40 7E8 0105 410580 extra\n",f);rewind(f);
    assert(n47_replay_read(f,&ms,&src,req,reply,&len)==1 && ms==0 && src==0x7e8 && len==4);
    assert(n47_replay_read(f,&ms,&src,req,reply,&len)==-1);fclose(f);
    puts("N47 offline OBD decode OK");return 0;
}
