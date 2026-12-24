#ifndef N47_SPORT_REFRESH_H
#define N47_SPORT_REFRESH_H
#include "sport_app.h"
#include "sport_telemetry.h"
/* Renderer thread only. No diagnostic or disk I/O. */
static int n47_sport_refresh(N47SportApp *app,N47Telemetry *m,cicfw_u32 now)
{
    CicFwN47Display d;
    int r;
    if(!app || !app->panel.root) return -1;
    r=n47_telemetry_read(m,now,1500u,&d);
    n47_panel_snapshot(&app->panel,&d);
    return r;
}
#endif
