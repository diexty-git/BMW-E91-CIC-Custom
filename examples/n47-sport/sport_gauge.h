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
#endif
