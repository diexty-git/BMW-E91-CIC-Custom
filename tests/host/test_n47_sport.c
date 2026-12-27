#include <assert.h>
#include "../../examples/n47-sport/sport_gfx.h"
#include "../../examples/n47-sport/sport_display.h"
#include "../../examples/n47-sport/sport_lifecycle.h"
static int gfx_w=1280,gfx_closed,gfx_presented;
static int mock_gfx_open(void **c,int *w,int *h){*c=&gfx_w;*w=gfx_w;*h=480;return 0;}
static int mock_gfx_present(void *c,const unsigned char *p,unsigned stride){assert(c==&gfx_w && stride==5120 && p[0]==0x12);gfx_presented++;return 0;}
static int mock_display_present(void *c,const unsigned char *p,unsigned stride){assert(c==&gfx_w && p && stride==5120);gfx_presented++;return 0;}
static int mock_gfx_close(void *c){assert(c==&gfx_w);gfx_closed++;return 0;}
#include "../../examples/n47-sport/sport_gauge.h"
#include "../../examples/n47-sport/sport_dial.h"
#include "../../examples/n47-sport/sport_view.c"
#include "../../examples/n47-sport/sport_panel.h"
#include "../../examples/n47-sport/sport_input.h"
#include "../../examples/n47-sport/sport_config.h"
#include "../../examples/n47-sport/sport_storage.h"
#include "../../examples/n47-sport/sport_apply.h"
#include "../../examples/n47-sport/sport_settings.h"
#include "../../examples/n47-sport/sport_settings_view.h"
#include "../../examples/n47-sport/sport_settings_keys.h"
#include "../../examples/n47-sport/sport_app.h"
#include "../../examples/n47-sport/sport_save_queue.h"
#include "../../examples/n47-sport/sport_save_worker.h"
#include "../../examples/n47-sport/sport_persistence.h"
#include "../../examples/n47-sport/sport_queue_worker.h"
#include "../../examples/n47-sport/sport_save_service.h"
#include "../../examples/n47-sport/sport_telemetry.h"
#include "../../examples/n47-sport/sport_refresh.h"
#include "../../examples/n47-sport/sport_diag_job.h"
#include "../../examples/n47-sport/sport_diag_view.h"
#include "../../examples/n47-sport/sport_diag_controller.h"
#include "../../examples/n47-sport/sport_shell.h"
#include "../../examples/n47-sport/sport_shell_persist.h"
#include "../../examples/n47-sport/sport_report_export.h"
static unsigned mock_identify(int (*cancel)(void *),void *ctx,CicFwDiagFrame *f)
{
    while(!cancel(ctx)) usleep(1000);
    memset(f,0,sizeof *f);
    return 42;
}
typedef struct { unsigned opens,reads,closes; cicfw_u32 first,second; int fail; } MockData;
static int data_open(void *p,int (*cancel)(void *),void *ctx,cicfw_u32 deadline)
{
    MockData *m=p;(void)deadline;m->opens++;return cancel(ctx)?-1:0;
}
static int data_sample(void *p,int (*cancel)(void *),void *ctx,cicfw_u32 deadline,CicFwN47Values *v)
{
    MockData *m=p;cicfw_u32 now;
    (void)deadline;
    if(cancel(ctx) || n47_data_clock(&now))return -1;
    ++m->reads;
    if(m->reads==1)m->first=now;
    else {m->second=now;if(m->fail)return -1;}
    memset(v,0,sizeof *v);
    v->signal[N47_RPM].valid=v->signal[N47_TORQUE_NM].valid=1;
    v->signal[N47_RPM].updated=v->signal[N47_TORQUE_NM].updated=now;
    v->signal[N47_RPM].value=3000;v->signal[N47_TORQUE_NM].value=350;
    return 1;
}
static void data_close(void *p){((MockData *)p)->closes++;}
static unsigned pointer_pixels;
static void test_flush(lv_disp_drv_t *drv,const lv_area_t *area,lv_color_t *pixels)
{
    long i,n=(long)(area->x2-area->x1+1)*(area->y2-area->y1+1);
    for(i=0;i<n;i++)
        if(lv_color_to32(pixels[i])==lv_color_to32(lv_color_hex(0xffefd8)))
            pointer_pixels++;
    lv_disp_flush_ready(drv);
}
static int contains(lv_obj_t *obj,const char *s)
{
    unsigned i;
    if(lv_obj_check_type(obj,&lv_label_class) && strstr(lv_label_get_text(obj),s)) return 1;
    for(i=0;i<lv_obj_get_child_cnt(obj);i++)
        if(contains(lv_obj_get_child(obj,i),s)) return 1;
    return 0;
}
int main(void)
{
    static lv_color_t pixels[1280*8];
    lv_disp_draw_buf_t draw;
    lv_disp_drv_t driver;
    N47SportView v;
    CicFwN47Display d;
    CicFwN47Values values;
    lv_obj_t *previous;
    unsigned i,j;
    assert(n47_gauge_angle(0,200)==1500);
    assert(n47_gauge_angle(100,200)==2700);
    assert(n47_gauge_angle(200,200)==3900);
    assert(n47_gauge_angle(201,200)==3900);
    assert(n47_gauge_angle(-1,200)==1500);
    assert(n47_gauge_angle(1,0)==-1);
    assert(n47_gauge_angle(200,400)==2700);
    {
        N47GaugePoint p[3];
        n47_gauge_triangle(100,100,80,32768,0,p);
        assert(p[0].x==164 && p[0].y==100);
        assert(p[1].x==180 && p[1].y==107);
        assert(p[2].x==180 && p[2].y==93);
        n47_gauge_triangle(100,100,80,0,-32768,p);
        assert(p[0].x==100 && p[0].y==36);
        assert(p[1].x==107 && p[1].y==20);
        assert(p[2].x==93 && p[2].y==20);
    }
    {
        N47SportConfig c,loaded;
        char buf[128];
        n47_config_defaults(&c);
        assert(c.power==200 && c.torque==400);
        c.theme=6; c.page=1; c.power=500; c.torque=1000;
        assert(n47_config_format(&c,buf,sizeof buf)==0);
        assert(n47_config_parse(buf,&loaded)==0);
        assert(loaded.theme==6 && loaded.page==1 && loaded.power==500 && loaded.torque==1000);
        assert(n47_config_parse("version=1\ntheme=99\npage=0\npower=200\ntorque=400\n",&loaded)==-1);
        assert(loaded.theme==6);
        assert(n47_config_format(&c,buf,4)==-1);
        {
            char dir[]="/tmp/n47-config-XXXXXX";
            char path[256];
            assert(mkdtemp(dir));
            assert(n47_storage_save(dir,&c)==0);
            assert(n47_storage_load(dir,&loaded)==0 && loaded.power==500);
            c.power=501;
            assert(n47_storage_save(dir,&c)==-1);
            assert(n47_storage_load(dir,&loaded)==0 && loaded.power==500);
            snprintf(path,sizeof path,"%s/sport_config.ini",dir);
            assert(unlink(path)==0);
            assert(rmdir(dir)==0);
        }
        c.power=501;
        assert(n47_config_format(&c,buf,sizeof buf)==-1);
    }
    {
        N47SportConfig cfg={0,0,200,400};
        N47SportSettings settings;
        assert(n47_settings_begin(&settings,&cfg)==0);
        settings.field=N47_SETTING_POWER;
        assert(n47_settings_adjust(&settings,1)==0 && settings.draft.power==250);
        assert(n47_settings_finish(&settings,&cfg,0)==0 && cfg.power==200);
        assert(n47_settings_begin(&settings,&cfg)==0);
        settings.field=N47_SETTING_TORQUE;
        for(i=0;i<20;i++) assert(n47_settings_adjust(&settings,1)==0);
        assert(n47_settings_finish(&settings,&cfg,1)==0 && cfg.torque==1000);
        assert(n47_settings_adjust(&settings,1)==-1);
    }
    {
        N47SaveQueue q;
        N47SportConfig cfg={0,0,200,400},loaded;
        char dir[]="/tmp/n47-queue-XXXXXX",path[256];
        assert(mkdtemp(dir));
        assert(n47_save_queue_init(&q)==0);
        assert(n47_save_queue_drain(&q,dir)==0);
        assert(n47_save_queue_submit(&q,&cfg)==0);
        cfg.theme=1;
        assert(n47_save_queue_submit(&q,&cfg)==0);
        assert(n47_save_queue_drain(&q,"relative")==-1);
        assert(n47_save_queue_drain(&q,dir)==1);
        assert(n47_storage_load(dir,&loaded)==0 && loaded.theme==1);
        assert(n47_save_queue_drain(&q,dir)==0);
        n47_save_queue_destroy(&q);
        snprintf(path,sizeof path,"%s/sport_config.ini",dir);
        assert(unlink(path)==0 && rmdir(dir)==0);
    }
    {
        N47SaveWorker worker;
        N47SportConfig cfg={1,0,200,400},loaded;
        char dir[]="/tmp/n47-worker-XXXXXX",path[256];
        memset(&worker,0,sizeof worker);
        assert(mkdtemp(dir));
        assert(n47_save_worker_start(&worker,dir,&cfg)==0);
        cfg.theme=2;
        assert(n47_save_worker_start(&worker,dir,&cfg)==-1);
        assert(n47_save_worker_join(&worker)==0);
        assert(n47_storage_load(dir,&loaded)==0 && loaded.theme==1);
        assert(n47_save_worker_start(&worker,dir,&cfg)==0);
        assert(n47_save_worker_join(&worker)==0);
        assert(n47_storage_load(dir,&loaded)==0 && loaded.theme==2);
        snprintf(path,sizeof path,"%s/sport_config.ini",dir);
        assert(unlink(path)==0 && rmdir(dir)==0);
    }
    {
        N47SaveQueue q;
        N47QueueWorker w;
        N47SportConfig cfg={2,0,200,400},loaded;
        char dir[]="/tmp/n47-qworker-XXXXXX",path[256];
        memset(&w,0,sizeof w);
        assert(mkdtemp(dir));
        assert(n47_save_queue_init(&q)==0);
        assert(n47_save_queue_submit(&q,&cfg)==0);
        assert(n47_queue_worker_start(&w,&q,dir)==0);
        assert(n47_queue_worker_start(&w,&q,dir)==-1);
        assert(n47_queue_worker_join(&w)==1);
        assert(n47_storage_load(dir,&loaded)==0 && loaded.theme==2);
        assert(n47_queue_worker_start(&w,&q,dir)==0);
        assert(n47_queue_worker_join(&w)==0);
        n47_save_queue_destroy(&q);
        snprintf(path,sizeof path,"%s/sport_config.ini",dir);
        assert(unlink(path)==0 && rmdir(dir)==0);
    }
    {
        N47Telemetry m;
        CicFwN47Values values;
        CicFwN47Display display;
        memset(&values,0,sizeof values);
        assert(n47_telemetry_init(&m)==0);
        assert(n47_telemetry_read(&m,1000,1500,&display)==0 && !display.power_valid);
        values.signal[N47_RPM].value=3000;
        values.signal[N47_RPM].updated=1000;
        values.signal[N47_RPM].valid=1;
        values.signal[N47_TORQUE_NM].value=350;
        values.signal[N47_TORQUE_NM].updated=1000;
        values.signal[N47_TORQUE_NM].valid=1;
        assert(n47_telemetry_publish(&m,&values)==0);
        assert(n47_telemetry_read(&m,1200,1500,&display)==0 && display.power_valid);
        assert(n47_telemetry_read(&m,2500,1500,&display)==0 && !display.power_valid);
        memset(&values,0,sizeof values);
        assert(n47_telemetry_publish(&m,&values)==0);
        assert(n47_telemetry_read(&m,2600,1500,&display)==0 && display.status[N47_RPM]==N47_MISSING);
        n47_telemetry_destroy(&m);
    }
    {
        N47DiagJob job,other;
        CicFwDiagFrame identity;
        unsigned state=0;
        assert(n47_diag_exclusive_start(&job,mock_identify)==0);
        assert(!n47_diag_job_finished(&job));
        assert(n47_diag_exclusive_start(&other,mock_identify)==-1);
        n47_diag_job_cancel(&job);
        assert(n47_diag_exclusive_join(&job,&state,&identity)==0);
        assert(n47_diag_exclusive_start(&other,mock_identify)==0);
        n47_diag_job_cancel(&other);
        assert(n47_diag_exclusive_join(&other,NULL,NULL)==0);
        assert(state==42 && identity.size==0);
    }
    {
        char dir[]="/tmp/n47-report-XXXXXX",path[512],buf[128];
        CicFwDiagFrame f;
        FILE *stream;
        memset(&f,0,sizeof f);
        f.source=0x12; f.target=0xf7; f.size=3;
        f.bytes[0]=0x5a; f.bytes[1]=0x80; f.bytes[2]=0x41;
        assert(mkdtemp(dir));
        assert(n47_report_export(dir,&f)==0);
        assert(n47_report_export(dir,&f)==-1);
        snprintf(path,sizeof path,"%s/N47_DDE_IDENTITY.TXT",dir);
        stream=fopen(path,"r"); assert(stream);
        assert(fgets(buf,sizeof buf,stream));
        assert(strstr(buf,"5A8041"));
        assert(fclose(stream)==0);
        assert(unlink(path)==0);
        f.size=0;
        assert(n47_report_export(dir,&f)==-1);
        assert(rmdir(dir)==0);
    }
    {
        N47SportGfx g;
        CicFwGfxV1 api={CICFW_GFX_ABI_MAJOR,sizeof api,mock_gfx_open,mock_gfx_present,mock_gfx_close,NULL,NULL};
        lv_area_t area={0,0,0,0};
        lv_color_t pixel;
        memset(&pixel,0x12,sizeof pixel);
        assert(n47_gfx_open(&g,&api)==0);
        assert(n47_gfx_blit(&g,&area,&pixel,0)==0 && !gfx_presented);
        assert(n47_gfx_blit(&g,&area,&pixel,1)==0 && gfx_presented==1);
        area.x1=-1;
        assert(n47_gfx_blit(&g,&area,&pixel,1)==-1);
        assert(n47_gfx_close(&g)==0 && gfx_closed==1);
        gfx_w=800;
        assert(n47_gfx_open(&g,&api)==-1 && gfx_closed==2);
    }
    lv_init();
    lv_disp_draw_buf_init(&draw,pixels,0,1280*8);
    lv_disp_drv_init(&driver);
    driver.hor_res=1280; driver.ver_res=480; driver.draw_buf=&draw; driver.flush_cb=test_flush;
    assert(lv_disp_drv_register(&driver));
    previous=lv_scr_act();
    {
        N47SportLifecycle app;
        CicFwGfxV1 api={CICFW_GFX_ABI_MAJOR,sizeof api,mock_gfx_open,mock_display_present,mock_gfx_close,NULL,NULL};
        CicFwKeyEventV1 key={sizeof key,CICFW_KEY_BACK,1,1};
        lv_disp_t *old=lv_disp_get_default();
        char dir[]="/tmp/n47-life-XXXXXX";
        assert(mkdtemp(dir));
        gfx_w=1280;
        assert(n47_lifecycle_open(&app,&api,dir,mock_identify)==0);
        assert(n47_lifecycle_step(&app,50)==0);
        {
            const N47DataOps ops={data_open,data_sample,data_close};
            MockData m={0};unsigned tries;
            N47DiagJob blocked;
            m.fail=1;
            assert(!n47_lifecycle_start_data(&app,&ops,&m));
            assert(n47_lifecycle_start_data(&app,&ops,&m)==-1);
            assert(n47_diag_exclusive_start(&blocked,mock_identify)==-1);
            for(tries=0;tries<2000 && !app.shell.sport.panel.power.valid;tries++){
                usleep(1000);assert(!n47_lifecycle_step(&app,1));
            }
            assert(app.shell.sport.panel.power.valid);
            for(tries=0;tries<2500 && app.data_active;tries++){
                usleep(1000);assert(!n47_lifecycle_step(&app,20));
            }
            assert(!app.data_active && !app.shell.sport.panel.power.valid);
            assert(!strcmp(lv_label_get_text(app.data_status),"DATA SOURCE UNAVAILABLE"));
            assert(m.opens==1 && m.reads==2 && m.closes==1);
            assert((cicfw_u32)(m.second-m.first)>=1000u);
            memset(&m,0,sizeof m);
            assert(!n47_lifecycle_start_data(&app,&ops,&m));
            for(tries=0;tries<2000 && !app.shell.sport.panel.power.valid;tries++){
                usleep(1000);assert(!n47_lifecycle_step(&app,1));
            }
            assert(app.shell.sport.panel.power.valid);
            key.key=CICFW_KEY_DOWN;
            assert(n47_lifecycle_key(&app,&key)==N47_APP_HANDLED);
            assert(!app.shell.sport.panel.power.valid);
            assert(n47_lifecycle_start_data(&app,&ops,&m)==-1);
            for(tries=0;tries<2000 && app.data_active;tries++){
                usleep(1000);assert(!n47_lifecycle_step(&app,1));
            }
            assert(!app.data_active && m.closes==1);
            key.key=CICFW_KEY_BACK;
            assert(n47_lifecycle_key(&app,&key)==N47_APP_HANDLED);
            assert(!app.shell.diag.view.root);
            memset(&m,0,sizeof m);
            assert(!n47_lifecycle_start_data(&app,&ops,&m));
            for(tries=0;tries<2000 && !app.shell.sport.panel.power.valid;tries++){
                usleep(1000);assert(!n47_lifecycle_step(&app,1));
            }
            assert(app.shell.sport.panel.power.valid);
            for(tries=0;tries<2000;tries++){
                int rc=n47_lifecycle_close(&app);
                assert(rc>=0);
                if(!rc)break;
                usleep(1000);
            }
            assert(!app.live && m.closes==1);
            assert(!n47_lifecycle_open(&app,&api,dir,mock_identify));
            assert(!strcmp(lv_label_get_text(app.data_status),"NO DATA SOURCE"));
        }
        key.key=CICFW_KEY_DOWN;
        assert(n47_lifecycle_key(&app,&key)==N47_APP_HANDLED);
        key.key=CICFW_KEY_PUSH;
        assert(n47_lifecycle_key(&app,&key)==N47_APP_HANDLED);
        assert(app.shell.diag.active);
        {
            int rc;
            unsigned tries=0;
            do {
                rc=n47_lifecycle_close(&app);
                if(rc==1) usleep(1000);
            } while(rc==1 && ++tries<2000);
            assert(rc==0 && !app.live);
        }
        lv_disp_set_default(old);
        assert(rmdir(dir)==0);
    }
    {
        N47SportDisplay display;
        CicFwGfxV1 api={CICFW_GFX_ABI_MAJOR,sizeof api,mock_gfx_open,mock_display_present,mock_gfx_close,NULL,NULL};
        lv_disp_t *old=lv_disp_get_default();
        int before=gfx_presented;
        gfx_w=1280;
        assert(n47_display_open(&display,&api)==0);
        lv_obj_set_style_bg_color(lv_disp_get_scr_act(display.display),lv_color_hex(0x123456),0);
        assert(n47_display_step(&display,50)==0);
        lv_refr_now(display.display);
        assert(gfx_presented>before && !display.gfx.error);
        assert(n47_display_close(&display)==0);
        lv_disp_set_default(old);
    }
    {
        N47SportShell shell;
        N47SaveService service;
        N47SportConfig cfg,loaded;
        CicFwKeyEventV1 key={sizeof key,CICFW_KEY_PUSH,1,1};
        char dir[]="/tmp/n47-shell-XXXXXX",path[512];
        assert(mkdtemp(dir));
        n47_config_defaults(&cfg);
        assert(n47_save_service_start(&service,dir)==0);
        assert(n47_shell_create(&shell,previous,&cfg,mock_identify)==0);
        assert(n47_shell_persist_key(&shell,&service,&key)==N47_APP_HANDLED);
        key.key=CICFW_KEY_CW;
        assert(n47_shell_persist_key(&shell,&service,&key)==N47_APP_HANDLED);
        key.key=CICFW_KEY_PUSH;
        assert(n47_shell_persist_key(&shell,&service,&key)==N47_APP_SAVE);
        assert(n47_shell_destroy(&shell)==0);
        assert(n47_save_service_stop(&service)==0);
        assert(n47_storage_load(dir,&loaded)==0 && loaded.theme==1);
        snprintf(path,sizeof path,"%s/sport_config.ini",dir);
        assert(unlink(path)==0 && rmdir(dir)==0);
    }
    {
        N47SportShell shell;
        N47SportConfig cfg;
        CicFwKeyEventV1 key={sizeof key,CICFW_KEY_DOWN,1,1};
        n47_config_defaults(&cfg);
        assert(n47_shell_create(&shell,previous,&cfg,mock_identify)==0);
        assert(n47_shell_key(&shell,&key)==N47_APP_HANDLED);
        assert(shell.diag.view.root && !shell.diag.active);
        assert(n47_shell_refresh(&shell)==0);
        key.key=CICFW_KEY_BACK;
        assert(n47_shell_key(&shell,&key)==N47_APP_HANDLED);
        assert(!shell.diag.view.root);
        assert(n47_shell_destroy(&shell)==0);
    }
    {
        N47DiagController c;
        CicFwKeyEventV1 key={sizeof key,CICFW_KEY_PUSH,1,1};
        unsigned tries;
        assert(n47_diag_controller_create(&c,previous,mock_identify)==0);
        assert(!c.active);
        assert(n47_diag_controller_key(&c,&key)==0 && c.active);
        assert(n47_diag_controller_key(&c,&key)==0);
        assert(n47_diag_controller_destroy(&c)==-1);
        key.key=CICFW_KEY_BACK;
        assert(n47_diag_controller_key(&c,&key)==0);
        for(tries=0;tries<2000 && c.active;tries++) {
            assert(n47_diag_controller_refresh(&c)>=0);
            usleep(1000);
        }
        assert(!c.active);
        assert(n47_diag_controller_key(&c,&key)==1);
        assert(n47_diag_controller_destroy(&c)==0);
    }
    {
        N47DiagView view;
        CicFwN47Session session={N47_IDLE,0};
        CicFwDiagFrame f;
        memset(&f,0,sizeof f);
        f.source=0x12; f.target=0xf7; f.size=3;
        f.bytes[0]=0x5a; f.bytes[1]=0x80; f.bytes[2]=0x41;
        assert(n47_diag_view_create(&view,previous)==0);
        assert(cicfw_n47_start(&session,0));
        n47_diag_view_update(&view,session.state,NULL);
        assert(contains(view.root,"Identifying"));
        n47_diag_view_update(&view,cicfw_n47_step(&session,1,&f,0,0),&f);
        assert(contains(view.root,"5A8041"));
        assert(contains(view.root,"unverified"));
        n47_diag_view_update(&view,N47_TIMEOUT,NULL);
        assert(contains(view.root,"Timeout") && !contains(view.root,"5A8041"));
        n47_diag_view_update(&view,N47_CANCELLED,NULL);
        assert(contains(view.root,"Cancelled"));
        n47_diag_view_destroy(&view);
    }
    {
        N47SportApp app;
        N47Telemetry m;
        N47SportConfig cfg={0,0,200,400};
        CicFwN47Values values;
        memset(&values,0,sizeof values);
        assert(n47_telemetry_init(&m)==0);
        assert(n47_app_create(&app,previous,&cfg)==0);
        assert(n47_sport_refresh(&app,&m,1000)==0);
        assert(contains(app.panel.power_text,"-- PS"));
        values.signal[N47_RPM].value=3000;
        values.signal[N47_RPM].updated=1000;
        values.signal[N47_RPM].valid=1;
        values.signal[N47_TORQUE_NM].value=350;
        values.signal[N47_TORQUE_NM].updated=1000;
        values.signal[N47_TORQUE_NM].valid=1;
        assert(n47_telemetry_publish(&m,&values)==0);
        assert(n47_sport_refresh(&app,&m,1200)==0);
        assert(contains(app.panel.power_text,"149 PS"));
        assert(contains(app.panel.torque_text,"350 Nm"));
        assert(n47_sport_refresh(&app,&m,2500)==0);
        assert(contains(app.panel.power_text,"-- PS"));
        assert(contains(app.panel.torque_text,"-- Nm"));
        n47_app_destroy(&app);
        n47_telemetry_destroy(&m);
    }
    {
        N47SaveService service;
        N47SportApp app;
        N47SportConfig cfg={0,0,200,400},loaded;
        CicFwKeyEventV1 key={sizeof key,CICFW_KEY_PUSH,1,1};
        char dir[]="/tmp/n47-service-XXXXXX",path[256];
        assert(mkdtemp(dir));
        assert(n47_save_service_start(&service,dir)==0);
        assert(n47_app_create(&app,previous,&cfg)==0);
        assert(n47_save_service_key(&service,&app,&key)==N47_APP_HANDLED);
        key.key=CICFW_KEY_CW;
        assert(n47_save_service_key(&service,&app,&key)==N47_APP_HANDLED);
        key.key=CICFW_KEY_PUSH;
        assert(n47_save_service_key(&service,&app,&key)==N47_APP_SAVE);
        n47_app_destroy(&app);
        assert(n47_save_service_stop(&service)==0);
        assert(n47_storage_load(dir,&loaded)==0 && loaded.theme==1);
        snprintf(path,sizeof path,"%s/sport_config.ini",dir);
        assert(unlink(path)==0 && rmdir(dir)==0);
    }
    {
        N47SportApp app;
        N47SaveQueue q;
        N47SportConfig cfg,loaded;
        CicFwKeyEventV1 key={sizeof key,CICFW_KEY_PUSH,1,1};
        char dir[]="/tmp/n47-persist-XXXXXX",path[256];
        assert(mkdtemp(dir));
        assert(n47_persistence_load(dir,&cfg)==-1 && cfg.power==200);
        assert(n47_save_queue_init(&q)==0);
        assert(n47_app_create(&app,previous,&cfg)==0);
        assert(n47_persistence_key(&app,&q,&key)==N47_APP_HANDLED);
        key.key=CICFW_KEY_CW;
        assert(n47_persistence_key(&app,&q,&key)==N47_APP_HANDLED);
        key.key=CICFW_KEY_PUSH;
        assert(n47_persistence_key(&app,&q,&key)==N47_APP_SAVE);
        assert(n47_save_queue_drain(&q,dir)==1);
        n47_app_destroy(&app);
        assert(n47_persistence_load(dir,&loaded)==0 && loaded.theme==1);
        assert(n47_app_create(&app,previous,&loaded)==0 && app.input.theme==1);
        n47_app_destroy(&app);
        n47_save_queue_destroy(&q);
        snprintf(path,sizeof path,"%s/sport_config.ini",dir);
        assert(unlink(path)==0 && rmdir(dir)==0);
    }
    {
        N47SportApp app;
        N47SportConfig cfg={0,0,200,400};
        CicFwKeyEventV1 key={sizeof key,CICFW_KEY_PUSH,1,1};
        assert(n47_app_create(&app,previous,&cfg)==0);
        assert(n47_app_key(&app,&key)==N47_APP_HANDLED && app.settings.active);
        key.key=CICFW_KEY_CW;
        assert(n47_app_key(&app,&key)==N47_APP_HANDLED);
        key.key=CICFW_KEY_PUSH;
        assert(n47_app_key(&app,&key)==N47_APP_SAVE && app.config.theme==1);
        assert(!app.view.root && app.input.theme==1);
        assert(n47_app_key(&app,&key)==N47_APP_HANDLED);
        key.key=CICFW_KEY_BACK;
        assert(n47_app_key(&app,&key)==N47_APP_HANDLED && !app.view.root);
        assert(n47_app_key(&app,&key)==N47_APP_EXIT);
        n47_app_destroy(&app);
        assert(!app.panel.root);
    }
    {
        N47SportConfig cfg={0,0,200,400};
        N47SportSettings settings;
        N47SettingsView view;
        assert(n47_settings_begin(&settings,&cfg)==0);
        assert(n47_settings_view_create(&view,previous,&settings)==0);
        assert(contains(view.root,"Classic E-Series"));
        settings.field=N47_SETTING_POWER;
        assert(n47_settings_adjust(&settings,1)==0);
        n47_settings_view_update(&view,&settings);
        assert(contains(view.root,"250 PS"));
        {
            CicFwKeyEventV1 key={sizeof key,CICFW_KEY_DOWN,1,1};
            assert(n47_settings_key(&view,&settings,&cfg,&key)==N47_SETTINGS_CHANGED);
            assert(settings.field==N47_SETTING_TORQUE);
            key.key=CICFW_KEY_CW;
            assert(n47_settings_key(&view,&settings,&cfg,&key)==N47_SETTINGS_CHANGED);
            assert(contains(view.root,"500 Nm"));
            key.key=CICFW_KEY_PUSH;
            assert(n47_settings_key(&view,&settings,&cfg,&key)==N47_SETTINGS_COMMIT);
            assert(cfg.power==250 && cfg.torque==500 && !settings.active);
            assert(n47_settings_begin(&settings,&cfg)==0);
            key.key=CICFW_KEY_BACK;
            assert(n47_settings_key(&view,&settings,&cfg,&key)==N47_SETTINGS_CANCEL);
        }
        lv_obj_update_layout(view.root);
        n47_settings_view_destroy(&view);
        assert(!view.root);
    }
    {
        N47SportDial dial;
        assert(n47_dial_create(&dial,previous,240,200,0xff6037)==0);
        n47_dial_update(&dial,100,1);
        assert(!lv_obj_has_flag(dial.meter,LV_OBJ_FLAG_HIDDEN));
        n47_dial_update(&dial,0,0);
        assert(!lv_obj_has_flag(dial.meter,LV_OBJ_FLAG_HIDDEN));
        assert(dial.needle->opa==LV_OPA_TRANSP);
        assert(n47_dial_color(&dial,0x36aaff)==0);
        assert(lv_color_to32(dial.arc->type_data.arc.color)==lv_color_to32(lv_color_hex(0x36aaff)));
        assert(lv_color_to32(dial.shade->type_data.arc.color)==lv_color_to32(lv_color_hex(0x0d2a3f)));
        assert(lv_color_to32(dial.rim->type_data.arc.color)==lv_color_to32(lv_color_hex(0x36aaff)));
        assert(n47_dial_dim(0xffffffUL)==0x3f3f3fUL);
        assert(n47_dial_color(&dial,0x1000000UL)==-1);
        n47_dial_update(&dial,50,1);
        assert(dial.needle->opa==LV_OPA_COVER && dial.needle->end_value==50);
        n47_dial_triangle(&dial,1);
        assert(dial.triangle && dial.needle->opa==LV_OPA_TRANSP);
        n47_dial_update(&dial,100,1);
        assert(dial.valid && dial.value==100 && dial.needle->opa==LV_OPA_TRANSP);
        pointer_pixels=0;
        lv_obj_invalidate(dial.meter);
        lv_refr_now(NULL);
        assert(pointer_pixels>0);
        n47_dial_update(&dial,0,0);
        assert(!dial.valid);
        pointer_pixels=0;
        lv_refr_now(NULL);
        assert(pointer_pixels==0);
        n47_dial_triangle(&dial,0);
        n47_dial_update(&dial,50,1);
        assert(dial.needle->opa==LV_OPA_COVER);
        lv_obj_del(dial.meter);
    }
    {
        N47SportPanel panel;
        N47SportInput input={0,0,0};
        CicFwKeyEventV1 key={sizeof key,CICFW_KEY_CW,1,1};
        assert(n47_panel_create(&panel,previous,0)==0);
        assert(n47_input_key(&panel,&input,&key)==N47_INPUT_HANDLED && panel.page==1);
        key.key=CICFW_KEY_PUSH;
        assert(n47_input_key(&panel,&input,&key)==N47_INPUT_HANDLED && input.editing);
        key.key=CICFW_KEY_CW;
        assert(n47_input_key(&panel,&input,&key)==N47_INPUT_HANDLED && input.preview==1);
        key.key=CICFW_KEY_BACK;
        assert(n47_input_key(&panel,&input,&key)==N47_INPUT_HANDLED && !input.editing && input.theme==0);
        assert(n47_input_key(&panel,&input,&key)==N47_INPUT_EXIT);
        key.pressed=0;
        assert(n47_input_key(&panel,&input,&key)==N47_INPUT_IGNORED);
        n47_panel_page(&panel,0);
        n47_panel_update(&panel,10,1,20,1);
        n47_panel_update(&panel,110,1,220,1);
        assert(panel.power.value==10 && panel.torque.value==20);
        n47_panel_step(&panel,110);
        assert(panel.power.value==60 && panel.torque.value==120);
        n47_panel_step(&panel,110);
        assert(panel.power.value==110 && panel.torque.value==220);
        n47_panel_update(&panel,0,0,0,0);
        n47_panel_step(&panel,220);
        assert(!panel.power.valid && !panel.torque.valid);
        n47_panel_update(&panel,42,1,119,1);
        assert(panel.power.value==42 && panel.torque.value==119);
        assert(!strcmp(lv_label_get_text(panel.power_text),"42 PS"));
        assert(!strcmp(lv_label_get_text(panel.torque_text),"119 Nm"));
        assert(!strcmp(lv_label_get_text(panel.metrics[1]),"Rail: --"));
        for(i=0;i<N47_THEME_COUNT;i++) assert(n47_panel_theme(&panel,i)==0);
        assert(n47_panel_theme(&panel,N47_THEME_COUNT)==-1);
        n47_panel_update(&panel,0,0,0,0);
        assert(!panel.power.valid && !panel.torque.valid);
        assert(!strcmp(lv_label_get_text(panel.power_text),"-- PS"));
        memset(&d,0,sizeof d);
        d.status[N47_RPM]=N47_VALID; d.value[N47_RPM]=2600;
        d.status[N47_COOLANT_C]=N47_VALID; d.value[N47_COOLANT_C]=88;
        d.boost_valid=1; d.boost_bar=0.49;
        n47_panel_snapshot(&panel,&d);
        assert(!strcmp(lv_label_get_text(panel.metrics[0]),"Boost: 0.49 bar"));
        assert(!strcmp(lv_label_get_text(panel.metrics[3]),"Coolant: 88 C"));
        assert(!strcmp(lv_label_get_text(panel.metrics[5]),"Engine speed: 2600 rpm"));
        assert(!strcmp(lv_label_get_text(panel.metrics[1]),"Rail: --"));
        assert(n47_panel_page(&panel,1)==0);
        assert(!lv_obj_has_flag(panel.rpm_bar,LV_OBJ_FLAG_HIDDEN));
        assert(lv_bar_get_value(panel.rpm_bar)==2600);
        assert(n47_panel_page(&panel,2)==-1);
        assert(n47_panel_page(&panel,0)==0);
        assert(lv_obj_has_flag(panel.rpm_bar,LV_OBJ_FLAG_HIDDEN));
        d.status[N47_RPM]=N47_STALE;
        n47_panel_snapshot(&panel,&d);
        assert(!strcmp(lv_label_get_text(panel.metrics[5]),"Engine speed: --"));
        assert(lv_bar_get_value(panel.rpm_bar)==0);
        {
            N47SportConfig cfg={6,1,500,1000};
            lv_obj_t *meter=panel.power.meter;
            assert(n47_config_apply(&panel,&input,&cfg)==0);
            assert(panel.power.meter==meter && panel.power.maximum==500);
            assert(panel.torque.maximum==1000 && panel.page==1 && input.theme==6);
            assert(panel.power.arc->end_value==500 && panel.torque.rim->end_value==1000);
            cfg.power=501;
            assert(n47_config_apply(&panel,&input,&cfg)==-1 && panel.power.maximum==500);
        }
        n47_panel_destroy(&panel);
        assert(!panel.root);
    }
    assert(n47_sport_create(&v,800,480)==-1);
    for(i=0;i<10;i++) {
        assert(n47_sport_create(&v,1280,480)==0);
        memset(&values,0,sizeof values);
        cicfw_n47_values_invalidate(&values);
        values.signal[N47_RPM].valid=values.signal[N47_TORQUE_NM].valid=1;
        values.signal[N47_RPM].value=3000;
        values.signal[N47_TORQUE_NM].value=350;
        cicfw_n47_display_capture(&values,0,1000,&d);
        n47_sport_update(&v,&d);
        assert(d.power_valid && d.ps>149.49 && d.ps<149.50);
        assert(contains(v.power,"149"));
        assert(contains(v.torque,"350"));
        assert(contains(v.rpm,"3000"));
        assert(contains(v.boost,"Unavailable"));
        for(j=0;j<N47_THEME_COUNT;j++) {
            lv_obj_t *power=v.power;
            assert(n47_sport_set_theme(&v,j)==0);
            assert(v.power==power && contains(v.power,"149"));
            assert(lv_color_to32(lv_obj_get_style_bg_color(v.power,0))==
                   lv_color_to32(lv_color_hex(n47_palettes[j].tile)));
        }
        assert(n47_sport_set_theme(&v,N47_THEME_COUNT)==-1);
        lv_scr_load(cicfw_ui_screen(v.ui));
        lv_obj_update_layout(cicfw_ui_screen(v.ui));
        assert(lv_obj_get_x(v.power)+lv_obj_get_width(v.power)<=lv_obj_get_x(v.torque));
        assert(lv_obj_get_x(v.torque)+lv_obj_get_width(v.torque)<=lv_obj_get_x(v.rpm));
        assert(lv_obj_get_y(v.rpm)+lv_obj_get_height(v.rpm)<=lv_obj_get_y(v.boost));
        assert(lv_obj_get_x(v.boost)+lv_obj_get_width(v.boost)<=lv_obj_get_width(cicfw_ui_content(v.ui)));
        cicfw_n47_display_capture(&values,1000,1000,&d);
        n47_sport_update(&v,&d);
        assert(contains(v.power,"Unavailable"));
        assert(contains(v.rpm,"Unavailable"));
        n47_sport_destroy(&v);
        assert(!v.ui && lv_scr_act()==previous);
    }
    puts("N47 Sport Displays lifecycle OK");
    return 0;
}
