#ifndef N47_SPORT_STORAGE_H
#define N47_SPORT_STORAGE_H
#include "sport_config.h"
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
/* Worker only; single writer, trusted existing plugin data directory. */
static int n47_storage_path(const char *dir,char *path,unsigned cap,const char *suffix)
{
    int n;
    if(!dir || dir[0]!='/') return -1;
    n=snprintf(path,cap,"%s/%s",dir,suffix);
    return n>=0 && (unsigned)n<cap?0:-1;
}
static int n47_storage_load(const char *dir,N47SportConfig *out)
{
    char path[512],buf[128];
    FILE *f;
    size_t n;
    int bad;
    if(n47_storage_path(dir,path,sizeof path,"sport_config.ini")) return -1;
    f=fopen(path,"rb"); if(!f) return -1;
    n=fread(buf,1,sizeof buf,f);
    bad=ferror(f) || n>=sizeof buf || memchr(buf,0,n)!=NULL;
    if(fclose(f)) bad=1;
    if(bad) return -1;
    buf[n]=0;
    return n47_config_parse(buf,out);
}
static int n47_storage_save(const char *dir,const N47SportConfig *c)
{
    char path[512],tmp[512],buf[128];
    int fd,bad=0;
    FILE *f;
    size_t n;
    if(n47_config_format(c,buf,sizeof buf) ||
       n47_storage_path(dir,path,sizeof path,"sport_config.ini") ||
       n47_storage_path(dir,tmp,sizeof tmp,"sport_config.ini.XXXXXX")) return -1;
    fd=mkstemp(tmp); if(fd<0) return -1;
    f=fdopen(fd,"wb");
    if(!f) { close(fd); unlink(tmp); return -1; }
    n=strlen(buf);
    if(fwrite(buf,1,n,f)!=n || fflush(f) || fsync(fd)) bad=1;
    if(fclose(f)) bad=1;
    if(!bad && rename(tmp,path)==0) return 0;
    unlink(tmp); return -1;
}
#endif
