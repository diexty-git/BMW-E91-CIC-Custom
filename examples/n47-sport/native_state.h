#ifndef N47_NATIVE_STATE_H
#define N47_NATIVE_STATE_H
/* Single HMI owner. Completion alone never permits reuse: worker must be
 * joined and all child ownership resolved by the external control owner. */
enum {N47_NATIVE_IDLE,N47_NATIVE_STARTING,N47_NATIVE_RUNNING,
      N47_NATIVE_STOPPING,N47_NATIVE_RETIRING,N47_NATIVE_ERROR};
typedef struct {unsigned state;int shutdown;} N47NativeState;
static int n47_state_start(N47NativeState *s)
{
    if(!s || s->shutdown || s->state!=N47_NATIVE_IDLE)return -1;
    s->state=N47_NATIVE_STARTING;return 0;
}
static int n47_state_visible(N47NativeState *s)
{
    if(!s || s->shutdown || s->state!=N47_NATIVE_STARTING)return -1;
    s->state=N47_NATIVE_RUNNING;return 0;
}
static void n47_state_stop(N47NativeState *s)
{
    if(s && (s->state==N47_NATIVE_STARTING || s->state==N47_NATIVE_RUNNING))
        s->state=N47_NATIVE_STOPPING;
}
static void n47_state_shutdown(N47NativeState *s)
{
    if(s){s->shutdown=1;n47_state_stop(s);}
}
static int n47_state_done(N47NativeState *s)
{
    if(!s || (s->state!=N47_NATIVE_STARTING && s->state!=N47_NATIVE_RUNNING &&
              s->state!=N47_NATIVE_STOPPING))return -1;
    s->state=N47_NATIVE_RETIRING;return 0;
}
static int n47_state_retired(N47NativeState *s,int success)
{
    if(!s || s->state!=N47_NATIVE_RETIRING)return -1;
    s->state=success?N47_NATIVE_IDLE:N47_NATIVE_ERROR;return 0;
}
#endif
