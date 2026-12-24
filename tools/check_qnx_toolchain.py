#!/usr/bin/env python3
"""Check a locally licensed QNX 6.3 SDK without deploying anything."""
import tempfile
from pathlib import Path
from build import Tool, exe

def main():
    t = Tool()
    required = [t.bin / exe(n) for n in (
        'ntosh-gcc-3.3.5', 'ntosh-g++-3.3.5', 'ntosh-as', 'ntosh-ld', 'ntosh-strip')]
    required += [t.libc, t.libgcc]
    missing = [str(p) for p in required if not p.is_file()]
    if missing:
        raise SystemExit('Missing SDK components:\n' + '\n'.join(missing))
    print(t.run('ntosh-gcc-3.3.5', ['--version']))
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        src = root / 'probe.c'
        binary = root / 'probe'
        src.write_text('#include <stdio.h>\n#include <limits.h>\n'
                       '#if UINT_MAX != 0xffffffffU\n#error bad word size\n#endif\n'
                       'int main(void) { puts("SH4 probe"); return 0; }\n')
        t.run('ntosh-gcc-3.3.5', ['-m4', '-ml', '-Os', '-Wall', '-Werror', src, '-o', binary])
        header = binary.read_bytes()[:52]
        if len(header) != 52 or header[:6] != b'\x7fELF\x01\x01' or int.from_bytes(header[18:20], 'little') != 42:
            raise SystemExit('Expected ELF32 little-endian SuperH executable')
        print('QNX compiler/linker smoke test passed; target execution not tested.')

if __name__ == '__main__':
    main()
