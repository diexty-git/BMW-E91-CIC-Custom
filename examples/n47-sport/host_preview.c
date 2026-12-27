/* Host-only LVGL preview. No device I/O, no diagnostic transport. */
#if !defined(__linux__) || defined(__QNXNTO__)
#error Host preview requires Linux
#endif
#include "sport_shell.h"
#include "sport_display.h"
#include "sport_sim.h"
#include <assert.h>
static unsigned char frame[1280*480*4];
static int mock_open(void **c,int *w,int *h){*c=frame;*w=1280;*h=480;return 0;}
static int mock_present(void *c,const unsigned char *p,unsigned stride)
{
    if(c!=frame || stride!=5120) return -1;
    memcpy(frame,p,sizeof frame);return 0;
}
static int mock_close(void *c){return c==frame?0:-1;}
static unsigned no_diag(int (*cancel)(void *),void *ctx,CicFwDiagFrame *f)
{(void)cancel;(void)ctx;memset(f,0,sizeof *f);return N47_FAILED;}
static int save(const char *dir,const char *name)
{
    char path[512]; FILE *f; unsigned i; int rc=0;
    int n=snprintf(path,sizeof path,"%s/%s.ppm",dir,name);
    if(n<0 || (unsigned)n>=sizeof path)return -1;
    f=fopen(path,"wb");if(!f)return -1;
    if(fprintf(f,"P6\n1280 480\n255\n")<0)rc=-1;
    for(i=0;!rc && i<sizeof frame;i+=4){
        unsigned char rgb[3]={frame[i+2],frame[i+1],frame[i]};
        if(fwrite(rgb,1,3,f)!=3)rc=-1;
    }
    return fclose(f)||rc?-1:0;
}
int main(int argc,char **argv)
{
    N47SportDisplay display;
    N47SportShell shell;
    N47SportConfig cfg;
    CicFwGfxV1 gfx={0};
    CicFwN47Values values;
    CicFwN47Display snapshot;
    CicFwKeyEventV1 key={0};
    lv_obj_t *demo;
    unsigned ms;
    if(argc!=2)return 2;
    gfx.abi_major=CICFW_GFX_ABI_MAJOR;gfx.struct_size=sizeof gfx;
    gfx.open=mock_open;gfx.present=mock_present;gfx.close=mock_close;
    lv_init();assert(!n47_display_open(&display,&gfx));
    n47_config_defaults(&cfg);assert(!n47_shell_create(&shell,lv_disp_get_scr_act(display.display),&cfg,no_diag));
    demo=lv_label_create(shell.sport.panel.root);
    lv_label_set_text(demo,"SIMULATION / NO VEHICLE DATA");
    lv_obj_set_style_text_color(demo,lv_color_hex(0xffbd66),0);
    lv_obj_set_style_text_font(demo,&lv_font_montserrat_20,0);
    lv_obj_align(demo,LV_ALIGN_TOP_RIGHT,-24,16);
    key.struct_size=sizeof key;key.pressed=1;key.steps=1;
    for(ms=0;ms<=12000;ms+=20){
        if(ms%100==0){
            n47_sim_sample(ms,&values);
            cicfw_n47_display_capture(&values,ms,1500,&snapshot);
            assert(snapshot.power_valid && snapshot.boost_valid);
            n47_panel_snapshot(&shell.sport.panel,&snapshot);
        }
        if(ms==6500){key.key=CICFW_KEY_CW;assert(n47_shell_key(&shell,&key)==N47_APP_HANDLED);}
        n47_panel_step(&shell.sport.panel,20);
        assert(!n47_display_step(&display,20));
        if(ms==5500){lv_refr_now(display.display);assert(!save(argv[1],"sport"));}
        if(ms==8700){lv_refr_now(display.display);assert(!save(argv[1],"metrics"));}
    }
    cicfw_n47_display_capture(NULL,ms,1500,&snapshot);
    n47_panel_snapshot(&shell.sport.panel,&snapshot);
    assert(!shell.sport.panel.power.valid && !shell.sport.panel.torque.valid);
    assert(!n47_display_step(&display,40));
    lv_refr_now(display.display);
    assert(!save(argv[1],"no-data"));
    key.key=CICFW_KEY_BACK;assert(n47_shell_key(&shell,&key)==N47_APP_EXIT);
    assert(!n47_shell_destroy(&shell));assert(!n47_display_close(&display));
    puts("N47 simulated drive, iDrive page switch and disconnect OK");
    return 0;
}
