#ifndef CICFW_N47_SESSION_H
#define CICFW_N47_SESSION_H
#include "cicfw/n47_identity.h"

enum { N47_IDLE, N47_WAIT, N47_DONE, N47_FAILED, N47_TIMEOUT, N47_CANCELLED };
typedef struct {
    unsigned state;
    cicfw_u32 started;
} CicFwN47Session;

/* Pure one-shot state machine; caller owns transport and must close it on
 * terminal state. No retries, no background polling. Start only after
 * explicit user action and successful transport open. */
static int cicfw_n47_start(CicFwN47Session *s, cicfw_u32 now)
{
    if (!s || s->state != N47_IDLE) return 0;
    s->started = now;
    s->state = N47_WAIT;
    return 1;
}

static unsigned cicfw_n47_step(CicFwN47Session *s, cicfw_u32 now,
                               const CicFwDiagFrame *f, int cancel, int io_error)
{
    int kind;
    if (!s) return N47_FAILED;
    if (s->state != N47_WAIT) return s->state;
    if (cancel) s->state = N47_CANCELLED;
    else if (io_error) s->state = N47_FAILED;
    else if ((cicfw_u32)(now - s->started) >= 3000u) s->state = N47_TIMEOUT;
    else if (f) {
        kind = cicfw_n47_identity_classify(f);
        if (kind == CICFW_N47_IDENTITY) s->state = N47_DONE;
        else if (kind == CICFW_N47_NEGATIVE || kind == CICFW_N47_INVALID)
            s->state = N47_FAILED;
    }
    return s->state;
}
#endif
