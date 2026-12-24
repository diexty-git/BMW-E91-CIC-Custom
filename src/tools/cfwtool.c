/*
 * Ayudante del instalador USB (packaging/installer/copie_scr.plain.sh), igual que
 * dspload en el instalador de AA: el CIC no trae cmp ni una orden de reinicio limpio.
 *   cfwtool verify A B   -> 0 si A y B existen y son iguales byte a byte
 *   cfwtool sysreboot    -> sync + sysmgr_reboot() (reinicio limpio del CIC)
 *   cfwtool tmpl IN OUT MENU TITLE NAME -> copia IN a OUT sustituyendo @MENU@,
 *                         @TITLE@ y @NAME@ (entradas por plugin; el CIC no trae sed)
 * C89, sin dependencias fuera de libc.
 */
#include <stdio.h>
#include <dirent.h>
#include <errno.h>
#include <sys/stat.h>
#include <string.h>
#include <unistd.h>
#ifdef __QNXNTO__
#include <sys/sysmgr.h>
#endif


/* SHA-256, streaming, fixed-width arithmetic on SH4 and host. */
#include <limits.h>
#if UINT_MAX != 0xffffffffU
#error SHA256 requires a 32-bit unsigned int
#endif
typedef unsigned int sha_word;
static sha_word rr(sha_word x, unsigned n) { return (x >> n) | (x << (32-n)); }
static void sha_block(sha_word *h, const unsigned char *p)
{
    static const sha_word k[64] = {
      0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
      0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
      0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
      0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
      0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
      0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
      0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
      0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
    sha_word w[64],a,b,c,d,e,f,g,z,t,u;
    unsigned i;
    for(i=0;i<16;i++) w[i]=((sha_word)p[4*i]<<24)|((sha_word)p[4*i+1]<<16)|((sha_word)p[4*i+2]<<8)|p[4*i+3];
    for(i=16;i<64;i++) {
        t=w[i-15]; u=w[i-2];
        w[i]=w[i-16]+(rr(t,7)^rr(t,18)^(t>>3))+w[i-7]+(rr(u,17)^rr(u,19)^(u>>10));
    }
    a=h[0];b=h[1];c=h[2];d=h[3];e=h[4];f=h[5];g=h[6];z=h[7];
    for(i=0;i<64;i++) {
        t=z+(rr(e,6)^rr(e,11)^rr(e,25))+((e&f)^(~e&g))+k[i]+w[i];
        u=(rr(a,2)^rr(a,13)^rr(a,22))+((a&b)^(a&c)^(b&c));
        z=g;g=f;f=e;e=d+t;d=c;c=b;b=a;a=t+u;
    }
    h[0]+=a;h[1]+=b;h[2]+=c;h[3]+=d;h[4]+=e;h[5]+=f;h[6]+=g;h[7]+=z;
}
static int sha_file(const char *path, char out[65])
{
    sha_word h[8]={0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    sha_word bits_hi=0, bits_lo=0, previous;
    unsigned char p[64];
    size_t n;
    unsigned i;
    FILE *f=fopen(path,"rb");
    if(!f) return 1;
    while((n=fread(p,1,64,f))==64) {
        previous=bits_lo; bits_lo+=512U;
        if(bits_lo<previous) ++bits_hi;
        sha_block(h,p);
    }
    if(ferror(f)) { fclose(f); return 1; }
    if(fclose(f)) return 1;
    previous=bits_lo; bits_lo+=(sha_word)n*8U;
    if(bits_lo<previous) ++bits_hi;
    p[n++]=0x80;
    if(n>56) { memset(p+n,0,64-n); sha_block(h,p); n=0; }
    memset(p+n,0,56-n);
    for(i=0;i<4;i++) {
        p[63-i]=(unsigned char)(bits_lo>>(8*i));
        p[59-i]=(unsigned char)(bits_hi>>(8*i));
    }
    sha_block(h,p);
    for(i=0;i<8;i++) sprintf(out+8*i,"%08lx",(unsigned long)h[i]);
    return 0;
}

static int verify(const char *a, const char *b)
{
    FILE *fa = fopen(a, "rb"), *fb = fopen(b, "rb");
    char ba[4096], bb[4096];
    int same = fa && fb;
    while (same) {
        size_t na = fread(ba, 1, sizeof ba, fa), nb = fread(bb, 1, sizeof bb, fb);
        if (ferror(fa) || ferror(fb) || na != nb || memcmp(ba, bb, na) != 0)
            same = 0;
        else if (na == 0)
            break;
    }
    if (fa)
        fclose(fa);
    if (fb)
        fclose(fb);
    return same ? 0 : 1;
}

/* One process for the entire USB tree, including nested data files. */
static int verify_tree(const char *src, const char *dst, int depth)
{
    char a[512], b[512];
    DIR *dir;
    struct dirent *entry;
    struct stat st, copy;
    int bad = 0;
    if (depth > 24 || stat(src, &st) || stat(dst, &copy)) return 1;
    if (S_ISREG(st.st_mode))
        return !S_ISREG(copy.st_mode) || verify(src, dst);
    if (!S_ISDIR(st.st_mode) || !S_ISDIR(copy.st_mode)) return 1;
    dir = opendir(src);
    if (!dir) return 1;
    for (;;) {
        const char *name;
        errno = 0;
        entry = readdir(dir);
        if (!entry) { bad = errno != 0; break; }
        name = entry->d_name;
        if (!strcmp(name, ".") || !strcmp(name, "..")) continue;
        if (strlen(src)+strlen(name)+2 > sizeof a ||
            strlen(dst)+strlen(name)+2 > sizeof b) { bad = 1; break; }
        memcpy(a, src, strlen(src));
        a[strlen(src)] = '/';
        memcpy(a + strlen(src) + 1, name, strlen(name) + 1);
        memcpy(b, dst, strlen(dst));
        b[strlen(dst)] = '/';
        memcpy(b + strlen(dst) + 1, name, strlen(name) + 1);
        if (verify_tree(a, b, depth+1)) {
            fprintf(stderr, "verify failed: %s\n", a);
            bad = 1;
            break;
        }
    }
    closedir(dir);
    return bad;
}

/* TITLE is escaped for an XML attribute; MENU and NAME are checked by the installer. */
static int tmpl(const char *in, const char *out, const char *menu, const char *title,
                const char *name)
{
    static char buf[16384];
    FILE *f = fopen(in, "rb");
    size_t n, i;
    if (!f)
        return 1;
    n = fread(buf, 1, sizeof buf - 1, f);
    fclose(f);
    if (n == sizeof buf - 1)
        return 1;
    buf[n] = 0;
    f = fopen(out, "wb");
    if (!f)
        return 1;
    for (i = 0; i < n; ++i) {
        const char *v = 0;
        size_t k = 0;
        if (!strncmp(buf + i, "@MENU@", 6)) { v = menu; k = 6; }
        else if (!strncmp(buf + i, "@NAME@", 6)) { v = name; k = 6; }
        else if (!strncmp(buf + i, "@TITLE@", 7)) {
            const char *t;
            for (t = title; *t; ++t) {
                if (*t == '&') fputs("&amp;", f);
                else if (*t == '<') fputs("&lt;", f);
                else if (*t == '>') fputs("&gt;", f);
                else if (*t == '"') fputs("&quot;", f);
                else fputc(*t, f);
            }
            i += 6;
            continue;
        }
        if (v) {
            fputs(v, f);
            i += k - 1;
        } else
            fputc(buf[i], f);
    }
    return fclose(f) == 0 ? 0 : 1;
}

int main(int argc, char **argv)
{
    if (argc == 3 && !strcmp(argv[1], "sha256")) {
        char digest[65];
        if (sha_file(argv[2], digest)) return 1;
        puts(digest);
        return 0;
    }
    if (argc == 7 && strcmp(argv[1], "tmpl") == 0) {
        int a;
        for (a = 4; a < 7; ++a) { /* plugin.ini con CRLF */
            size_t n = strlen(argv[a]);
            if (n && argv[a][n - 1] == '\r')
                argv[a][n - 1] = 0;
        }
        return tmpl(argv[2], argv[3], argv[4], argv[5], argv[6]);
    }
    if (argc == 3 && !strcmp(argv[1], "rmdir")) {
        if (rmdir(argv[2]) == 0) return 0;
        perror(argv[2]);
        return 1;
    }
    if (argc == 4 && !strcmp(argv[1], "verify-tree"))
        return verify_tree(argv[2], argv[3], 0);
    if (argc == 2 && !strcmp(argv[1], "sync")) {
#ifdef __QNXNTO__
        sync();
#endif
        return 0;
    }
    if (argc == 4 && strcmp(argv[1], "verify") == 0)
        return verify(argv[2], argv[3]);
    if (argc == 2 && strcmp(argv[1], "sysreboot") == 0) {
#ifdef __QNXNTO__
        sync();
        sleep(1);
        sync();
        return sysmgr_reboot() == 0 ? 0 : 3;
#else
        printf("sysreboot (host: nada)\n");
        return 0;
#endif
    }
    fprintf(stderr, "uso: cfwtool rmdir DIR | verify A B | sysreboot | tmpl IN OUT MENU TITLE NAME\n");
    return 2;
}
