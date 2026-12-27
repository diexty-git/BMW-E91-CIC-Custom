#ifndef CICFW_N47_VALUES_H
#define CICFW_N47_VALUES_H
#include "cicfw/diag.h"

/* In-memory model only. No ECU mappings, I/O or polling. Single owner;
 * consumers must receive synchronized snapshots, not share mutable memory. */
enum {
    N47_RPM, N47_SPEED_KMH, N47_COOLANT_C, N47_OIL_C,
    N47_BOOST_ABS_KPA, N47_AMBIENT_KPA, N47_INTAKE_C,
    N47_VOLTAGE_V, N47_FUEL_LPH, N47_TORQUE_NM, N47_SIGNAL_COUNT
};
enum { N47_MISSING, N47_VALID, N47_STALE };
typedef struct {
    double value;
    cicfw_u32 updated;
    unsigned valid;
    /* Oldest constituent at updated; zero span for direct readings. */
    cicfw_u32 span_ms;
} CicFwN47Value;
typedef struct {
    CicFwN47Value signal[N47_SIGNAL_COUNT];
} CicFwN47Values;

/* Zero-initialize the model. Only validated decoders may publish values.
 * Caller must invalidate on disconnect and before clock wrap ambiguity. */
static unsigned cicfw_n47_value_status(const CicFwN47Value *v,cicfw_u32 now,
                                        cicfw_u32 max_age)
{
    cicfw_u32 elapsed;
    if (!v || !v->valid || v->span_ms>500u) return N47_MISSING;
    elapsed=(cicfw_u32)(now-v->updated);
    return elapsed>=max_age || elapsed<v->span_ms ? N47_STALE : N47_VALID;
}
static void cicfw_n47_values_invalidate(CicFwN47Values *v)
{
    unsigned i;
    if (!v) return;
    for(i=0;i<N47_SIGNAL_COUNT;i++) v->signal[i].valid=0;
}
#endif
