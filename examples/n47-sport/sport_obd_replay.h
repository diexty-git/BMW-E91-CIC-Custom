#ifndef N47_SPORT_OBD_REPLAY_H
#define N47_SPORT_OBD_REPLAY_H
#include "sport_obd.h"
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
/* Normalized text: millisecond decimal, ECU hex, request hex, response hex.
 * One complete response per line, no framing bytes, one selected ECU.
 * This is intentionally not an ELM327 or CAN log parser. */
static int n47_replay_uint(const char *s,int base,cicfw_u32 max,cicfw_u32 *out)
{
    char *end;unsigned long n;
    if(!s || !*s || *s=='-' || *s=='+')return -1;
    errno=0;n=strtoul(s,&end,base);
    if(errno || *end || n>max)return -1;
    *out=(cicfw_u32)n;return 0;
}
static int n47_replay_hex(const char *s,unsigned char *out,unsigned cap)
{
    unsigned i,n=(unsigned)strlen(s);
    if(!n || n%2 || n/2>cap)return -1;
    for(i=0;i<n;i+=2){
        char b[3];cicfw_u32 v;
        b[0]=s[i];b[1]=s[i+1];b[2]=0;
        if(n47_replay_uint(b,16,255,&v))return -1;
        out[i/2]=(unsigned char)v;
    }
    return (int)n/2;
}
/* Returns 1 record, 0 EOF, -1 malformed; refuses trailing columns. */
static int n47_replay_read(FILE *f,cicfw_u32 *ms,cicfw_u32 *source,
                           unsigned char req[2],unsigned char reply[4],unsigned *len)
{
    char line[128],t[16],ecu[16],q[16],a[16],extra;
    int n;
    if(!fgets(line,sizeof line,f))return ferror(f)?-1:0;
    if(!strchr(line,'\n') && !feof(f))return -1;
    if(sscanf(line,"%15s %15s %15s %15s %c",t,ecu,q,a,&extra)!=4 ||
       n47_replay_uint(t,10,60000,ms) || n47_replay_uint(ecu,16,0x1fffffffu,source) ||
       n47_replay_hex(q,req,2)!=2 || (n=n47_replay_hex(a,reply,4))<2)return -1;
    *len=(unsigned)n;return 1;
}
#endif
