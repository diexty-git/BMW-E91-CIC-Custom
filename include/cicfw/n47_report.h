#ifndef CICFW_N47_REPORT_H
#define CICFW_N47_REPORT_H
#include "cicfw/n47_identity.h"
#include <string.h>
/* Raw validated response only; no inferred ECU model or compatibility. */
#define CICFW_N47_REPORT_CAP (64u+2u*CICFW_DIAG_MAX)
static int cicfw_n47_report(const CicFwDiagFrame *f,char *out,unsigned cap)
{
    static const char prefix[]="DDE candidate 12/F7; raw response: ";
    static const char hex[]="0123456789ABCDEF";
    unsigned i,n=sizeof prefix-1u;
    if(!out || !cap) return -1;
    out[0]=0;
    if(cicfw_n47_identity_classify(f)!=CICFW_N47_IDENTITY ||
       cap<n+2u*f->size+1u) return -1;
    memcpy(out,prefix,n);
    for(i=0;i<f->size;i++) {
        out[n++]=hex[f->bytes[i]>>4];
        out[n++]=hex[f->bytes[i]&15u];
    }
    out[n]=0;
    return 0;
}
#endif
