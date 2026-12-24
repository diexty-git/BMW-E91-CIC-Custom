#ifndef N47_SPORT_GAUGE_H
#define N47_SPORT_GAUGE_H
/* Independent BMW-inspired 240 degree sweep, clockwise from lower left.
 * Angles in tenths of degrees, unwrapped to preserve interpolation.
 * Only call for valid readings; missing readings must hide the needle.
 * Supported display maxima: 1..10000. No floating point or allocation. */
static int n47_gauge_angle(int value,int maximum)
{
    if(maximum<=0 || maximum>10000) return -1;
    if(value<0) value=0;
    if(value>maximum) value=maximum;
    return 1500+(value*2400+maximum/2)/maximum;
}
/* Triangle points in screen coordinates, tip inward, base on outer rim.
 * Uses LVGL fixed-point trig via the caller's sine/cosine values (Q15). */
typedef struct { int x,y; } N47GaugePoint;
static void n47_gauge_triangle(int cx,int cy,int radius,int cosine,int sine,
                               N47GaugePoint p[3])
{
    int inner=radius-16, half=7;
    p[0].x=cx+inner*cosine/32768;
    p[0].y=cy+inner*sine/32768;
    p[1].x=cx+(radius*cosine-half*sine)/32768;
    p[1].y=cy+(radius*sine+half*cosine)/32768;
    p[2].x=cx+(radius*cosine+half*sine)/32768;
    p[2].y=cy+(radius*sine-half*cosine)/32768;
}
#endif
