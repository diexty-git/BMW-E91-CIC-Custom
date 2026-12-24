#ifndef N47_SPORT_APP_H
#define N47_SPORT_APP_H
#include "sport_settings_keys.h"
typedef struct {
    N47SportPanel panel;
    N47SportInput input;
    N47SportConfig config;
    N47SportSettings settings;
    N47SettingsView view;
} N47SportApp;
enum { N47_APP_IGNORED,N47_APP_HANDLED,N47_APP_EXIT,N47_APP_SAVE };
/* Stable address, renderer thread only. Caller loads/saves config on worker. */
static int n47_app_create(N47SportApp *a,lv_obj_t *parent,const N47SportConfig *cfg)
{
    if(!a || !parent || !n47_config_valid(cfg)) return -1;
    memset(a,0,sizeof *a);
    a->config=*cfg;
    if(n47_panel_create(&a->panel,parent,cfg->theme)) return -1;
    return n47_config_apply(&a->panel,&a->input,cfg);
}
static int n47_app_key(N47SportApp *a,const CicFwKeyEventV1 *k)
{
    int result;
    if(!a || !a->panel.root || !k || k->struct_size<sizeof *k || !k->pressed) return N47_APP_IGNORED;
    if(a->settings.active) {
        result=n47_settings_key(&a->view,&a->settings,&a->config,k);
        if(result==N47_SETTINGS_COMMIT || result==N47_SETTINGS_CANCEL) {
            n47_settings_view_destroy(&a->view);
            if(result==N47_SETTINGS_COMMIT) {
                n47_config_apply(&a->panel,&a->input,&a->config);
                return N47_APP_SAVE;
            }
        }
        return result==N47_SETTINGS_IGNORED?N47_APP_IGNORED:N47_APP_HANDLED;
    }
    if(k->key==CICFW_KEY_PUSH) {
        if(n47_settings_begin(&a->settings,&a->config)) return N47_APP_IGNORED;
        if(n47_settings_view_create(&a->view,a->panel.root,&a->settings)) {
            a->settings.active=0; return N47_APP_IGNORED;
        }
        return N47_APP_HANDLED;
    }
    result=n47_input_key(&a->panel,&a->input,k);
    return result==N47_INPUT_EXIT?N47_APP_EXIT:result==N47_INPUT_HANDLED?N47_APP_HANDLED:N47_APP_IGNORED;
}
static void n47_app_destroy(N47SportApp *a)
{
    if(!a) return;
    n47_settings_view_destroy(&a->view);
    n47_panel_destroy(&a->panel);
    memset(a,0,sizeof *a);
}
#endif
