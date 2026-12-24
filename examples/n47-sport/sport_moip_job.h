#ifndef N47_SPORT_MOIP_JOB_H
#define N47_SPORT_MOIP_JOB_H
#include "sport_diag_job.h"
#include "cicfw/n47_moip.h"
/* Explicit user action only; caller must exclude other diagnostic plugins.
 * No automatic retries or live data requests. */
static int n47_sport_moip_start(N47DiagJob *job)
{
    return n47_diag_exclusive_start(job,cicfw_n47_moip_identify);
}
#endif
