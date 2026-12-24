#ifndef N47_SPORT_REPORT_EXPORT_H
#define N47_SPORT_REPORT_EXPORT_H
#include "cicfw/n47_report.h"
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
/* Worker only. Explicit export to a verified, mounted USB directory.
 * Never overwrite an existing report; no directory creation. */
static int n47_report_export(const char *dir,const CicFwDiagFrame *f)
{
    char path[512],report[CICFW_N47_REPORT_CAP];
    int n,fd,bad=0;
    FILE *stream;
    if(!dir || dir[0]!='/' || cicfw_n47_report(f,report,sizeof report)) return -1;
    n=snprintf(path,sizeof path,"%s/N47_DDE_IDENTITY.TXT",dir);
    if(n<0 || (unsigned)n>=sizeof path) return -1;
    fd=open(path,O_WRONLY|O_CREAT|O_EXCL,0600);
    if(fd<0) return -1;
    stream=fdopen(fd,"w");
    if(!stream) { close(fd); unlink(path); return -1; }
    if(fprintf(stream,"%s\n",report)<0 || fflush(stream) || fsync(fd)) bad=1;
    if(fclose(stream)) bad=1;
    if(bad) { unlink(path); return -1; }
    return 0;
}
#endif
