import pathlib
import subprocess
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]

class N47PolicyTests(unittest.TestCase):
    def test_identity_only(self):
        source = r'''
#include "cicfw/n47_policy.h"
#include "cicfw/n47_identity.h"
int main(void) {
    unsigned a,b;
    CicFwDiagFrame f;
    unsigned char req[3] = {0x1a,0x80,0};
    for(a=0;a<256;a++) for(b=0;b<256;b++) {
        req[0]=(unsigned char)a; req[1]=(unsigned char)b;
        if(cicfw_n47_identity_allowed(0xf7,0x12,req,2) !=
           (a==0x1a && b==0x80)) return 1;
    }
    req[0]=0x1a; req[1]=0x80;
    for(a=0;a<256;a++) for(b=0;b<256;b++) {
        if(cicfw_n47_identity_allowed(a,b,req,2) !=
           (a==0xf7 && b==0x12)) return 2;
    }
    for(a=0;a<513;a++)
        if(cicfw_n47_identity_allowed(0xf7,0x12,req,a) != (a==2)) return 3;
    if(cicfw_n47_identity_allowed(0xf7,0x12,0,2)) return 4;
    if(cicfw_n47_identity_allowed(0x1f7,0x12,req,2)) return 5;
    f.source=0x12; f.target=0xf7; f.size=3;
    f.bytes[0]=0x5a; f.bytes[1]=0x80; f.bytes[2]=0x41;
    if(cicfw_n47_identity_classify(&f)!=CICFW_N47_IDENTITY) return 6;
    f.size=2;
    if(cicfw_n47_identity_classify(&f)!=CICFW_N47_INVALID) return 7;
    f.size=513;
    if(cicfw_n47_identity_classify(&f)!=CICFW_N47_INVALID) return 8;
    f.size=3; f.source=0x40;
    if(cicfw_n47_identity_classify(&f)!=CICFW_N47_UNRELATED) return 9;
    f.source=0x12; f.bytes[0]=0x7f; f.bytes[1]=0x1a;
    for(a=0;a<256;a++) {
        f.bytes[2]=(unsigned char)a;
        if(cicfw_n47_identity_classify(&f)!=(a==0x78?CICFW_N47_PENDING:CICFW_N47_NEGATIVE)) return 10;
    }
    f.bytes[1]=0x22;
    if(cicfw_n47_identity_classify(&f)!=CICFW_N47_UNRELATED) return 11;
    if(cicfw_n47_identity_classify(0)!=CICFW_N47_INVALID) return 12;
    return 0;
}
'''
        with tempfile.TemporaryDirectory() as tmp:
            src = pathlib.Path(tmp) / "policy.c"
            exe = pathlib.Path(tmp) / "policy"
            src.write_text(source)
            subprocess.run(["gcc", "-std=c89", "-O2", "-Wall", "-Werror",
                            "-I", str(ROOT / "include"), str(src), "-o", str(exe)], check=True)
            subprocess.run([str(exe)], check=True)

if __name__ == "__main__":
    unittest.main()
