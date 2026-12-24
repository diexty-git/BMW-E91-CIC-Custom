import pathlib
import subprocess
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]

class N47PolicyTests(unittest.TestCase):
    def test_identity_only(self):
        source = r'''
#include "cicfw/n47_policy.h"
int main(void) {
    unsigned a,b;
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
