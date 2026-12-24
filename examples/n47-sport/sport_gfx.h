#ifndef N47_SPORT_GFX_H
#define N47_SPORT_GFX_H
#include "cicfw/ui.h"
#include "cicfw/gfx.h"
#include <stdlib.h>
#include <string.h>
typedef struct {
    const CicFwGfxV1 *api;
    void *ctx;
    unsigned char *frame;
    int live,error;
} N47SportGfx;
/* One renderer thread; first frame is always full. */
static int n47_gfx_open(N47SportGfx *g,const CicFwGfxV1 *api)
{
    int w,h;
    if(!g || !api || api->abi_major!=CICFW_GFX_ABI_MAJOR ||
       api->struct_size<CICFW_GFX_BASE_SIZE || !api->open || !api->present || !api->close ||
       sizeof(lv_color_t)!=4) return -1;
    memset(g,0,sizeof *g); g->api=api;
    if(api->open(&g->ctx,&w,&h)) return -1;
    if(w!=1280 || h!=480) { api->close(g->ctx); return -1; }
    g->frame=calloc(1,1280u*480u*4u);
    if(!g->frame) { api->close(g->ctx); return -1; }
    g->live=1; return 0;
}
static int n47_gfx_blit(N47SportGfx *g,const lv_area_t *a,const lv_color_t *p,int last)
{
    unsigned y,w,h;
    if(!g || !g->live || g->error || !a || !p) return -1;
    if(a->x1<0 || a->y1<0 || a->x2>=1280 || a->y2>=480 ||
       a->x2<a->x1 || a->y2<a->y1) { g->error=1; return -1; }
    w=(unsigned)(a->x2-a->x1+1); h=(unsigned)(a->y2-a->y1+1);
    for(y=0;y<h;y++)
        memcpy(g->frame+((unsigned)(a->y1+y)*1280u+(unsigned)a->x1)*4u,p+y*w,w*4u);
    if(last && g->api->present(g->ctx,g->frame,1280u*4u)) { g->error=1; return -1; }
    return 0;
}
static int n47_gfx_close(N47SportGfx *g)
{
    int r;
    if(!g || !g->live) return -1;
    r=g->api->close(g->ctx); free(g->frame); memset(g,0,sizeof *g); return r;
}
#endif
