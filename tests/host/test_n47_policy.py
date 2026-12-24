import pathlib
import subprocess
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]

class N47PolicyTests(unittest.TestCase):
    def test_moip_adapter(self):
        source = r'''
#include "../../examples/n47-sport/sport_moip_job.h"
static unsigned opened, sent, closed, mode;
cicfw_u32 cicfw_clock_ms(void) { return 100u; }
int cicfw_moip_open_as(CicFwMoip *m,unsigned port,unsigned tester,cicfw_u32 d) {
    ++opened;
    if(port!=10200u || tester!=0xf7u || d!=5100u || mode==1) return -1;
    m->sock=1; return 0;
}
int cicfw_moip_send(void *p,unsigned target,unsigned tester,const unsigned char *r,unsigned n,cicfw_u32 d) {
    (void)p; ++sent;
    return target==0x12u && tester==0xf7u && n==2u && r[0]==0x1a && r[1]==0x80 && d==3100u && mode!=2 ? 0:-1;
}
int cicfw_moip_receive(void *p,CicFwDiagFrame *f,cicfw_u32 d) {
    (void)p;
    if(d!=3100u || mode==3) return -1;
    f->source=0x12; f->target=0xf7; f->size=3;
    f->bytes[0]=0x5a; f->bytes[1]=0x80; f->bytes[2]=0x41;
    return 1;
}
void cicfw_moip_close(void *p) { ((CicFwMoip *)p)->sock=-1; ++closed; }
int main(void) {
    CicFwN47Moip c;
    CicFwDiagFrame identity;
    unsigned char good[]={0x1a,0x80}, bad[]={0x14,0xff};
    for(mode=0;mode<4;mode++) {
        opened=sent=closed=0;
        if(cicfw_n47_moip_identify(0,0,&identity)!=(mode?N47_FAILED:N47_DONE)) return 1;
        if(identity.size!=(mode?0u:3u) || (!mode && identity.bytes[2]!=0x41)) return 7;
        if(opened!=1 || sent!=(mode==1?0u:1u) || closed!=(mode==1?0u:1u)) return 2;
    }
    {
        N47DiagJob job;
        unsigned state;
        mode=0; opened=sent=closed=0;
        if(n47_sport_moip_start(&job)) return 8;
        if(n47_diag_exclusive_join(&job,&state,&identity)) return 9;
        if(state!=N47_DONE || identity.size!=3 || opened!=1 || sent!=1 || closed!=1) return 10;
        mode=1;
        if(n47_sport_moip_start(&job)) return 11;
        n47_diag_job_cancel(&job);
        (void)n47_diag_job_finished(&job);
        if(n47_diag_exclusive_join(&job,&state,&identity)) return 12;
        if(state!=N47_FAILED && state!=N47_CANCELLED) return 13;
    }
    memset(&c,0,sizeof c); mode=0; sent=0;
    if(n47_moip_send(&c,0x12,0xf7,bad,2,3100)!=-1 || sent) return 3;
    if(n47_moip_send(&c,0x40,0xf7,good,2,3100)!=-1 || sent) return 4;
    if(n47_moip_send(&c,0x12,0xf7,good,2,3100)!=0 || sent!=1) return 5;
    if(n47_moip_send(&c,0x12,0xf7,good,2,3100)!=-1 || sent!=1) return 6;
    return 0;
}
'''
        with tempfile.TemporaryDirectory() as tmp:
            src = pathlib.Path(tmp) / "adapter.c"
            exe = pathlib.Path(tmp) / "adapter"
            src.write_text(source)
            subprocess.run(["gcc", "-std=c89", "-O2", "-Wall", "-Werror",
                            "-I", str(ROOT / "include"), "-I", str(ROOT / "tests" / "host"), "-pthread", str(src), "-o", str(exe)], check=True)
            subprocess.run([str(exe)], check=True)

    def test_identity_only(self):
        source = r'''
#include "cicfw/n47_worker.h"
#include "cicfw/n47_display.h"
#include "cicfw/n47_report.h"
static unsigned mode, opens, sends, reads, closes;
static int op(void *p,cicfw_u32 d) { (void)p;(void)d; ++opens; return mode==1?-1:0; }
static int tx(void *p,unsigned target,unsigned tester,const unsigned char *r,unsigned n,cicfw_u32 d) { (void)p;(void)d; ++sends; return mode==2 || !cicfw_n47_identity_allowed(tester,target,r,n)?-1:0; }
static int rx(void *p,CicFwDiagFrame *f,cicfw_u32 d) { (void)p;(void)d; ++reads; f->source=0x12; f->target=0xf7; f->size=3; f->bytes[0]=mode==4?0x7f:0x5a; f->bytes[1]=mode==4?0x1a:0x80; f->bytes[2]=mode==4?0x78:0x41; return mode==3?0:1; }
static void cl(void *p) { (void)p; ++closes; }
static cicfw_u32 clk(void *p) { (void)p; return 0; }
static int stop(void *p) { (void)p; return mode==5 || (mode==6 && opens); }
int main(void) {
    unsigned a,b;
    CicFwN47Values values;
    double kw,ps,bar;
    CicFwN47Display display;
    CicFwN47Transport transport={op,tx,rx,cl,clk,stop};
    unsigned expected[7]={N47_DONE,N47_FAILED,N47_FAILED,N47_TIMEOUT,N47_FAILED,N47_CANCELLED,N47_CANCELLED};
    CicFwDiagFrame f;
    CicFwN47Session session = {N47_IDLE,0};
    unsigned char req[3] = {0x1a,0x80,0};
    memset(&values,0,sizeof values);
    if(cicfw_n47_value_status(&values.signal[N47_RPM],0,1000)!=N47_MISSING) return 29;
    values.signal[N47_RPM].valid=1;
    values.signal[N47_RPM].updated=0xffffff00u;
    if(cicfw_n47_value_status(&values.signal[N47_RPM],0xffffff00u+999u,1000)!=N47_VALID) return 30;
    if(cicfw_n47_value_status(&values.signal[N47_RPM],0xffffff00u+1000u,1000)!=N47_STALE) return 31;
    cicfw_n47_values_invalidate(&values);
    if(cicfw_n47_value_status(&values.signal[N47_RPM],0,1000)!=N47_MISSING) return 32;
    if(cicfw_n47_power(&values,0,1000,&kw,&ps)) return 33;
    values.signal[N47_RPM].valid=values.signal[N47_TORQUE_NM].valid=1;
    values.signal[N47_RPM].updated=values.signal[N47_TORQUE_NM].updated=0;
    values.signal[N47_RPM].value=3000;
    values.signal[N47_TORQUE_NM].value=350;
    if(!cicfw_n47_power(&values,0,1000,&kw,&ps) || kw<109.95 || kw>109.96 || ps<149.49 || ps>149.51) return 34;
    if(cicfw_n47_power(&values,1000,1000,&kw,&ps) || kw!=0 || ps!=0) return 35;
    values.signal[N47_RPM].value=7000;
    if(cicfw_n47_power(&values,0,1000,&kw,&ps)) return 36;
    values.signal[N47_BOOST_ABS_KPA].valid=values.signal[N47_AMBIENT_KPA].valid=1;
    values.signal[N47_BOOST_ABS_KPA].value=250;
    values.signal[N47_AMBIENT_KPA].value=100;
    if(!cicfw_n47_gauge_boost(&values,0,1000,&bar) || bar!=1.5) return 37;
    values.signal[N47_AMBIENT_KPA].valid=0;
    if(cicfw_n47_gauge_boost(&values,0,1000,&bar) || bar!=0) return 38;
    memset(&values,0,sizeof values);
    values.signal[N47_RPM].valid=values.signal[N47_TORQUE_NM].valid=1;
    values.signal[N47_RPM].value=3000;
    values.signal[N47_TORQUE_NM].value=350;
    values.signal[N47_RPM].updated=100;
    values.signal[N47_TORQUE_NM].updated=600;
    cicfw_n47_display_capture(&values,700,1000,&display);
    if(!display.power_valid || display.status[N47_OIL_C]!=N47_MISSING || display.boost_valid) return 39;
    values.signal[N47_TORQUE_NM].updated=601;
    cicfw_n47_display_capture(&values,700,1000,&display);
    if(display.power_valid || display.kw!=0) return 40;
    cicfw_n47_display_capture(&values,1100,1000,&display);
    if(display.status[N47_RPM]!=N47_STALE || display.value[N47_RPM]!=0) return 41;
    if(!n47_pair_close(0xffffff00u,0x10u) || n47_pair_close(0,501)) return 42;
    cicfw_n47_display_capture(0,0,1000,&display);
    if(display.power_valid || display.status[N47_RPM]!=N47_MISSING) return 43;
    for(a=0;a<256;a++) for(b=0;b<256;b++) {
        req[0]=(unsigned char)a; req[1]=(unsigned char)b;
        if(cicfw_n47_identity_allowed(0xf7,0x12,req,2) !=
           (a==0x1a && b==0x80)) return 1;
    }
    req[0]=0x1a; req[1]=0x80;
    for(a=0;a<256;a++) for(b=0;b<256;b++) {
        if(cicfw_n47_identity_allowed(a,b,req,2) !=
           (a==0xf7 && b==0x12)) return 2;
    }
    for(a=0;a<513;a++)
        if(cicfw_n47_identity_allowed(0xf7,0x12,req,a) != (a==2)) return 3;
    if(cicfw_n47_identity_allowed(0xf7,0x12,0,2)) return 4;
    if(cicfw_n47_identity_allowed(0x1f7,0x12,req,2)) return 5;
    f.source=0x12; f.target=0xf7; f.size=3;
    f.bytes[0]=0x5a; f.bytes[1]=0x80; f.bytes[2]=0x41;
    if(cicfw_n47_identity_classify(&f)!=CICFW_N47_IDENTITY) return 6;
    {
        char report[CICFW_N47_REPORT_CAP];
        if(cicfw_n47_report(&f,report,sizeof report) ||
           strcmp(report,"DDE candidate 12/F7; raw response: 5A8041")) return 44;
        if(cicfw_n47_report(&f,report,5)!=-1 || report[0]) return 45;
        f.size=CICFW_DIAG_MAX;
        memset(f.bytes+3,0xff,CICFW_DIAG_MAX-3);
        if(cicfw_n47_report(&f,report,sizeof report) ||
           strlen(report)!=strlen("DDE candidate 12/F7; raw response: ")+2*CICFW_DIAG_MAX) return 46;
        f.size=513;
        if(cicfw_n47_report(&f,report,sizeof report)!=-1 || report[0]) return 47;
        f.size=3;
    }
    f.size=2;
    if(cicfw_n47_identity_classify(&f)!=CICFW_N47_INVALID) return 7;
    f.size=513;
    if(cicfw_n47_identity_classify(&f)!=CICFW_N47_INVALID) return 8;
    f.size=3; f.source=0x40;
    if(cicfw_n47_identity_classify(&f)!=CICFW_N47_UNRELATED) return 9;
    f.source=0x12; f.bytes[0]=0x7f; f.bytes[1]=0x1a;
    for(a=0;a<256;a++) {
        f.bytes[2]=(unsigned char)a;
        if(cicfw_n47_identity_classify(&f)!=(a==0x78?CICFW_N47_PENDING:CICFW_N47_NEGATIVE)) return 10;
    }
    f.bytes[1]=0x22;
    if(cicfw_n47_identity_classify(&f)!=CICFW_N47_UNRELATED) return 11;
    if(cicfw_n47_identity_classify(0)!=CICFW_N47_INVALID) return 12;
    if(!cicfw_n47_start(&session,0xffffff00u)) return 13;
    if(cicfw_n47_start(&session,0)) return 14;
    if(cicfw_n47_step(&session,0xffffff00u+2999u,0,0,0)!=N47_WAIT) return 15;
    if(cicfw_n47_step(&session,0xffffff00u+3000u,0,0,0)!=N47_TIMEOUT) return 16;
    if(cicfw_n47_start(&session,0)) return 17;
    session.state=N47_IDLE;
    cicfw_n47_start(&session,0);
    if(cicfw_n47_step(&session,1,0,1,0)!=N47_CANCELLED) return 18;
    session.state=N47_IDLE;
    cicfw_n47_start(&session,0);
    if(cicfw_n47_step(&session,1,0,0,1)!=N47_FAILED) return 19;
    session.state=N47_IDLE;
    cicfw_n47_start(&session,0);
    f.bytes[0]=0x7f; f.bytes[1]=0x1a; f.bytes[2]=0x78;
    if(cicfw_n47_step(&session,2999,&f,0,0)!=N47_WAIT) return 20;
    if(cicfw_n47_step(&session,3000,&f,0,0)!=N47_TIMEOUT) return 21;
    session.state=N47_IDLE;
    cicfw_n47_start(&session,0);
    f.bytes[0]=0x5a; f.bytes[1]=0x80; f.bytes[2]=0x41;
    if(cicfw_n47_step(&session,1,&f,0,0)!=N47_DONE) return 22;
    if(cicfw_n47_step(&session,4000,0,0,1)!=N47_DONE) return 23;
    for(mode=0;mode<7;mode++) {
        opens=sends=reads=closes=0;
        if(cicfw_n47_run_identity(&transport,0,&f)!=expected[mode]) return 24;
        if(f.size!=(mode?0u:3u) || (!mode && f.bytes[2]!=0x41)) return 28;
        if(closes!=(mode==1 || mode==5?0u:1u)) return 25;
        if(sends!=(mode==1 || mode==5 || mode==6?0u:1u)) return 26;
        if(mode==4 && reads!=64u) return 27;
    }
    return 0;
}
'''
        with tempfile.TemporaryDirectory() as tmp:
            src = pathlib.Path(tmp) / "policy.c"
            exe = pathlib.Path(tmp) / "policy"
            src.write_text(source)
            subprocess.run(["gcc", "-std=c89", "-O2", "-Wall", "-Werror",
                            "-I", str(ROOT / "include"), str(src), "-o", str(exe)], check=True)
            subprocess.run([str(exe)], check=True)

if __name__ == "__main__":
    unittest.main()
